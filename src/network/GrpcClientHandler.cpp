// ============================================================
// src/network/GrpcClientHandler.cpp
// ============================================================
#include "GrpcClientHandler.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QTimer>
#include <QPointer>
#include <QVariantMap>
#include <QtConcurrent/QtConcurrent>
#include <QThread>
#include <QRandomGenerator>

Q_LOGGING_CATEGORY(lcGrpcClient, "grpc.client")

// ─── Helpers ─────────────────────────────────────────────
static QJsonObject section(const QJsonObject &root, const char *key) {
    return root.value(key).toObject();
}
static QString strVal(const QJsonObject &obj, const char *key, const QString &def) {
    return obj.value(key).toString(def);
}
static int intVal(const QJsonObject &obj, const char *key, int def) {
    return obj.value(key).toInt(def);
}
static bool boolVal(const QJsonObject &obj, const char *key, bool def) {
    return obj.value(key).toBool(def);
}

// ─── Config Loader ───────────────────────────────────────
ClientConfig GrpcClientHandler::loadConfig(const QString &path)
{
    ClientConfig c;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        qCWarning(lcGrpcClient) << "Cannot open" << path << "- using defaults";
        return c;
    }

    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    f.close();

    if (err.error != QJsonParseError::NoError) {
        qCWarning(lcGrpcClient) << "JSON error in" << path << ":" << err.errorString();
        return c;
    }

    const QJsonObject root = doc.object();

    QJsonObject s = section(root, "server");
    if (!s.isEmpty()) {
        c.address = strVal(s, "address", c.address);
        c.port = static_cast<quint16>(intVal(s, "port", c.port));
    }

    QJsonObject ka = section(root, "keepalive");
    if (!ka.isEmpty()) {
        c.keepaliveTimeMs = intVal(ka, "time_ms", c.keepaliveTimeMs);
        c.keepaliveTimeoutMs = intVal(ka, "timeout_ms", c.keepaliveTimeoutMs);
        c.keepalivePermitWithoutCalls = boolVal(ka, "permit_without_calls", c.keepalivePermitWithoutCalls);
    }

    // Секции ниже ранее игнорировались — читаем и сохраняем для будущего.
    QJsonObject rc = section(root, "reconnect");
    if (!rc.isEmpty()) {
        c.reconnectBaseMs = intVal(rc, "base_ms", c.reconnectBaseMs);
        c.reconnectMaxMs  = intVal(rc, "max_ms", c.reconnectMaxMs);
        c.autoConnect     = boolVal(rc, "auto_connect", c.autoConnect);
    }

    QJsonObject hb = section(root, "heartbeat");
    if (!hb.isEmpty()) {
        c.heartbeatMs = intVal(hb, "interval_ms", c.heartbeatMs);
        c.heartbeatTimeoutMs = intVal(hb, "timeout_ms", c.heartbeatTimeoutMs);
    }

    c.logPrefix = strVal(root, "log_prefix", c.logPrefix);

    qCInfo(lcGrpcClient) << c.logPrefix << "Config loaded:" << path;
    return c;
}

// ─── Constructor ─────────────────────────────────────────
GrpcClientHandler::GrpcClientHandler(const ClientConfig &cfg, QObject *parent)
    : QObject(parent)
    , m_cfg(cfg)
    , m_stateTimer(new QTimer(this))
    , m_reconnectTimer(new QTimer(this))
{
    m_stateTimer->setInterval(1000);
    connect(m_stateTimer, &QTimer::timeout, this, &GrpcClientHandler::checkChannelState);

    m_reconnectTimer->setSingleShot(true);
    connect(m_reconnectTimer, &QTimer::timeout, this, &GrpcClientHandler::onReconnectTimeout);

    qCInfo(lcGrpcClient) << m_cfg.logPrefix << "Init |" << m_cfg.address << ":" << m_cfg.port
                         << "| keepalive:" << m_cfg.keepaliveTimeMs << "/" << m_cfg.keepaliveTimeoutMs;

    connectToServer();
}

GrpcClientHandler::~GrpcClientHandler()
{
    m_graceful.store(true);
    stopWatch();
    stopReconnectTimer();
    disconnectFromServer();
}

// ─── Public slots ────────────────────────────────────────
void GrpcClientHandler::connectToServer()
{
    // Защита от повторного входа, если уже идёт подключение
    if (m_connecting.load()) {
        qCDebug(lcGrpcClient) << "Already connecting, skip";
        return;
    }

    {
        QMutexLocker lock(&m_stubMutex);
        if (m_channel) {
            auto state = m_channel->GetState(false);
            if (state == GRPC_CHANNEL_READY) {
                qCWarning(lcGrpcClient) << "Already connected";
                return;
            }
            // Если канал в любом другом состоянии, пересоздадим его
            m_channel.reset();
            m_stub.reset();
        }
    }

    m_graceful.store(false);
    m_connecting.store(true);
    emit stateChanged("Connecting");

    std::shared_ptr<grpc::Channel> channel = createChannel();
    if (!channel) {
        updateConnectionState(false, "Channel creation failed");
        m_connecting.store(false);
        startReconnectTimer();
        return;
    }

    {
        QMutexLocker lock(&m_stubMutex);
        m_channel = channel;
        m_stub = fieldops::FieldOpsService::NewStub(m_channel);
    }

    m_stateTimer->start();
    checkChannelState(); // первичная проверка

    // Запускаем асинхронное ожидание соединения.
    // Захватываем локальную копию канала (shared_ptr) и QPointer на this,
    // чтобы не обращаться к разрушенному объекту.
    QPointer<GrpcClientHandler> self(this);
    QtConcurrent::run([self, channel]() {
        auto deadline = std::chrono::system_clock::now() + std::chrono::seconds(5);
        bool ok = channel->WaitForConnected(deadline);

        if (!self)
            return;
        QMetaObject::invokeMethod(self, [self, ok]() {
            if (!self)
                return;
            self->m_connecting.store(false); // сбрасываем флаг
            if (ok) {
                self->m_reconnectAttempt.store(0); // сброс backoff
                self->updateConnectionState(true, "Connected");
                self->stopReconnectTimer(); // успех – останавливаем таймер переподключения
                // Подписываемся на состояние (первый снапшот придёт сразу).
                self->startWatch();
            } else {
                self->updateConnectionState(false, "Connection timeout");
                // Запускаем переподключение через задержку
                self->startReconnectTimer();
            }
        }, Qt::QueuedConnection);
    });
}

void GrpcClientHandler::disconnectFromServer()
{
    m_graceful.store(true);
    m_connecting.store(false);
    stopWatch();
    stopReconnectTimer();
    m_stateTimer->stop();
    {
        QMutexLocker lock(&m_stubMutex);
        m_stub.reset();
        m_channel.reset();
    }
    updateConnectionState(false, "Disconnected");
    qCInfo(lcGrpcClient) << m_cfg.logPrefix << "Disconnected";
}

// ─── Потокобезопасный снимок стаба ───────────────────────
std::shared_ptr<fieldops::FieldOpsService::Stub> GrpcClientHandler::stubSnapshot() const
{
    QMutexLocker lock(&m_stubMutex);
    return m_stub;
}

// ─── Общая обработка ошибки RPC ──────────────────────────
void GrpcClientHandler::handleRpcError(const QString &rpcName, const QString &what)
{
    qCWarning(lcGrpcClient) << rpcName << "error:" << what;
    emit stateChanged("RPC Error");
    // Реконнектом управляет единый механизм (checkChannelState/onReconnectTimeout),
    // чтобы избежать шторма переподключений из разных веток.
}

// ─── RPC вызовы ──────────────────────────────────────────
void GrpcClientHandler::sendGetGroupingFiles()
{
    fieldops::GroupingFilesRequest request;
    qDebug(lcGrpcClient) << "sendGetGroupingFiles";

    auto stub = stubSnapshot();
    if (!stub) {
        qCWarning(lcGrpcClient) << "GetGroupingFiles: stub not ready";
        emit stateChanged("Connecting");
        startReconnectTimer();
        return;
    }

    auto *watcher = new QFutureWatcher<fieldops::GroupingFilesResponse>(this);
    connect(watcher, &QFutureWatcher<fieldops::GroupingFilesResponse>::finished,
            this, [this, watcher]() {
                try {
                    auto response = watcher->result();
                    QStringList files;
                    for (const auto &file : response.files()) {
                        files.append(QString::fromStdString(file.full_path()));
                    }
                    emit groupingFilesReceived(files);
//                    qDebug(lcGrpcClient) << "groupingFilesReceived F:" << files;
                } catch (const std::exception &e) {
                    handleRpcError("GetGroupingFiles", e.what());
                }
                watcher->deleteLater();
            });

    QFuture<fieldops::GroupingFilesResponse> future = QtConcurrent::run([stub, request]() -> fieldops::GroupingFilesResponse {
        fieldops::GroupingFilesResponse response;
        grpc::ClientContext context;
        context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(15));
        auto status = stub->GetGroupingFiles(&context, request, &response);
        if (!status.ok())
            throw std::runtime_error(status.error_message());
        return response;
    });

    watcher->setFuture(future);
}
void GrpcClientHandler::sendOpenFile(const QString &relPath)
{
    fieldops::FileOpenRequest request;
    request.set_full_path(relPath.toStdString());

    auto stub = stubSnapshot();
    if (!stub) {
        qCWarning(lcGrpcClient) << "OpenFile: stub not ready";
        emit stateChanged("Connecting");
        startReconnectTimer();
        return;
    }

    auto *watcher = new QFutureWatcher<fieldops::FileOpenResponse>(this);
    connect(watcher, &QFutureWatcher<fieldops::FileOpenResponse>::finished,
            this, [this, watcher]() {
                try {
                    auto response = watcher->result();
                    emit fileOpenResult(response.success(), QString::fromStdString(response.message()));
                } catch (const std::exception &e) {
                    handleRpcError("OpenFile", e.what());
                }
                watcher->deleteLater();
            });

    QFuture<fieldops::FileOpenResponse> future = QtConcurrent::run([stub, request]() -> fieldops::FileOpenResponse {
        fieldops::FileOpenResponse response;
        grpc::ClientContext context;
        context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(10));
        auto status = stub->OpenFile(&context, request, &response);
        if (!status.ok())
            throw std::runtime_error(status.error_message());
        return response;
    });

    watcher->setFuture(future);
}
void GrpcClientHandler::sendSaveFile(const QString &relPath)
{
    // TODO(future): SaveFile пока не реализован — в протоколе отсутствует RPC.
    // Возвращаем явный отрицательный результат вместо тихого «ничего не произошло».
    Q_UNUSED(relPath)
    qCWarning(lcGrpcClient) << "SaveFile: not implemented in protocol yet";
    emit fileSaveResult(false, QStringLiteral("Сохранение пока не поддерживается сервером"));
}
void GrpcClientHandler::sendDeleteFile(const QString &relPath) {
    fieldops::FileDeleteRequest request;
    request.set_full_path(relPath.toStdString());

    auto stub = stubSnapshot();
    if (!stub) {
        qCWarning(lcGrpcClient) << "DeleteFile: stub not ready";
        emit stateChanged("Connecting");
        startReconnectTimer();
        return;
    }

    auto *watcher = new QFutureWatcher<fieldops::FileDeleteResponse>(this);
    connect(watcher, &QFutureWatcher<fieldops::FileDeleteResponse>::finished,
            this, [this, watcher]() {
                try {
                    auto response = watcher->result();
                    emit fileDeleteResult(response.success(), QString::fromStdString(response.message()));
                } catch (const std::exception &e) {
                    handleRpcError("DeleteFile", e.what());
                }
                watcher->deleteLater();
            });

    QFuture<fieldops::FileDeleteResponse> future = QtConcurrent::run([stub, request]() -> fieldops::FileDeleteResponse {
        fieldops::FileDeleteResponse response;
        grpc::ClientContext context;
        context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(10));
        auto status = stub->DeleteFile(&context, request, &response);
        if (!status.ok())
            throw std::runtime_error(status.error_message());
        return response;
    });

    watcher->setFuture(future);
}
void GrpcClientHandler::sendGetListCategories() {
    fieldops::ListCategoriesRequest request;
    qDebug(lcGrpcClient) << "sendGetListCategories";

    auto stub = stubSnapshot();
    if (!stub) {
        qCWarning(lcGrpcClient) << "GetListCategories: stub not ready";
        emit stateChanged("Connecting");
        startReconnectTimer();
        return;
    }

    auto *watcher = new QFutureWatcher<fieldops::ListCategoriesResponse>(this);
    connect(watcher, &QFutureWatcher<fieldops::ListCategoriesResponse>::finished,
            this, [this, watcher]() {
                try {
                    auto response = watcher->result();
                    QStringList files;
                    for (const auto &file : response.files()) {
                        files.append(QString::fromStdString(file.name()));
                    }
                    emit listCategoriesReceived(files);
                    qDebug(lcGrpcClient) << "listCategoriesReceived :" << files;
                } catch (const std::exception &e) {
                    handleRpcError("GetListCategories", e.what());
                }
                watcher->deleteLater();
            });

    QFuture<fieldops::ListCategoriesResponse> future = QtConcurrent::run([stub, request]() -> fieldops::ListCategoriesResponse {
        fieldops::ListCategoriesResponse response;
        grpc::ClientContext context;
        context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(15));
        auto status = stub->GetListCategories(&context, request, &response);
        if (!status.ok())
            throw std::runtime_error(status.error_message());
        return response;
    });

    watcher->setFuture(future);
}

void GrpcClientHandler::sendGetListTypesByCategory(const QString &category)
{
    fieldops::ListTypesByCategoryRequest request;
    request.set_category(category.toStdString());
    qDebug(lcGrpcClient) << "sendGetListTypesByCategory :" << category;

    auto stub = stubSnapshot();
    if (!stub) {
        qCWarning(lcGrpcClient) << "GetListTypesByCategory: stub not ready";
        emit stateChanged("Connecting");
        startReconnectTimer();
        return;
    }

    auto *watcher = new QFutureWatcher<fieldops::ListTypesByCategoryResponse>(this);
    connect(watcher, &QFutureWatcher<fieldops::ListTypesByCategoryResponse>::finished,
            this, [this, watcher]() {
                try {
                    auto response = watcher->result();
                    QStringList types;
                    for (const auto &type : response.types()) {
                        types.append(QString::fromStdString(type.name()));
                    }
                    emit /*listTypesReceived*/listTypesByCategoryReceived(types);
                    qDebug(lcGrpcClient) << "listTypesReceived :" << types;
                } catch (const std::exception &e) {
                    handleRpcError("GetListTypesByCategory", e.what());
                }
                watcher->deleteLater();
            });

    QFuture<fieldops::ListTypesByCategoryResponse> future = QtConcurrent::run([stub, request]() -> fieldops::ListTypesByCategoryResponse {
        fieldops::ListTypesByCategoryResponse response;
        grpc::ClientContext context;
        context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(15));
        auto status = stub->GetListTypesByCategory(&context, request, &response);
        if (!status.ok())
            throw std::runtime_error(status.error_message());
        return response;
    });

    watcher->setFuture(future);
}

// ─── WatchState (server-streaming) ───────────────────────
void GrpcClientHandler::startWatch()
{
    std::lock_guard<std::recursive_mutex> wl(m_watchThreadMutex);

    auto stub = stubSnapshot();
    if (!stub) {
        qCWarning(lcGrpcClient) << "WatchState: stub not ready";
        return;
    }

    // Перед новым стартом обязательно завершаем предыдущий поток (если он ещё жив).
    // Иначе присваивание joinable std::thread вызывает std::terminate().
    if (m_watchThread.joinable()) {
        {
            std::lock_guard<std::mutex> lk(m_watchMutex);
            if (m_watchCtx)
                m_watchCtx->TryCancel();
        }
        m_watchStop.store(true);
        if (m_watchThread.get_id() == std::this_thread::get_id())
            m_watchThread.detach();
        else
            m_watchThread.join();
    }

    m_watchStop.store(false);
    m_watchRunning.store(true);
    qCInfo(lcGrpcClient) << "WatchState: subscribing...";

    m_watchThread = std::thread([this, stub]() {
        fieldops::StateRequest request;
        grpc::ClientContext context;
        {
            std::lock_guard<std::mutex> lk(m_watchMutex);
            m_watchCtx = &context;
        }

        auto reader = stub->WatchState(&context, request);
        fieldops::StateSnapshot snap;

        // Читаем поток до закрытия/отмены.
        while (!m_watchStop.load() && reader->Read(&snap)) {
            const bool    workMode = snap.work_mode();
            const quint64 version  = static_cast<quint64>(snap.version());
            const quint64 epoch    = static_cast<quint64>(snap.epoch());

            // Правило применения снимка:
            //  - если epoch изменился (сервер перезапустился / новое поколение) —
            //    принимаем безусловно и сбрасываем версию (version у сервера снова с 0);
            //  - иначе отбрасываем устаревшие/дублирующиеся снимки по version.
            if (epoch != m_lastEpoch.load()) {
                m_lastEpoch.store(epoch);
                m_lastVersion.store(version);
            } else {
                if (version <= m_lastVersion.load())
                    continue;
                m_lastVersion.store(version);
            }

            QMetaObject::invokeMethod(this, [this, workMode, version]() {
                emit stateSnapshotReceived(workMode, version);
            }, Qt::QueuedConnection);
        }

        grpc::Status status = reader->Finish();

        {
            std::lock_guard<std::mutex> lk(m_watchMutex);
            m_watchCtx = nullptr;
        }
        m_watchRunning.store(false);

        if (!m_watchStop.load()) {
            qCWarning(lcGrpcClient) << "WatchState ended:" << QString::fromStdString(status.error_message());
            // Стрим оборвался (сервер пропал). Переподключением управляет
            // checkChannelState/onReconnectTimeout — клиент ждёт возврата сервера.
            QMetaObject::invokeMethod(this, [this]() {
                emit stateChanged("Watch ended");
            }, Qt::QueuedConnection);
        }
    });
}

void GrpcClientHandler::stopWatch()
{
    std::lock_guard<std::recursive_mutex> wl(m_watchThreadMutex);

    {
        std::lock_guard<std::mutex> lk(m_watchMutex);
        if (m_watchCtx)
            m_watchCtx->TryCancel();
    }
    m_watchStop.store(true);

    if (m_watchThread.joinable()) {
        if (m_watchThread.get_id() == std::this_thread::get_id()) {
            // Вызов из самого watch-потока — отцепляем, чтобы не было self-join.
            m_watchThread.detach();
        } else {
            m_watchThread.join();
        }
    }
    m_watchRunning.store(false);
}

void GrpcClientHandler::sendSetWorkMode(bool mode)
{
    fieldops::SetWorkModeRequest request;
    request.set_mode(mode);
    qDebug(lcGrpcClient) << "sendSetWorkMode :" << mode;

    auto stub = stubSnapshot();
    if (!stub) {
        qCWarning(lcGrpcClient) << "SetWorkMode: stub not ready";
        emit stateChanged("Connecting");
        startReconnectTimer();
        return;
    }

    auto *watcher = new QFutureWatcher<fieldops::SetWorkModeResponse>(this);
    connect(watcher, &QFutureWatcher<fieldops::SetWorkModeResponse>::finished,
            this, [this, watcher]() {
                try {
                    auto response = watcher->result();
                    emit workModeSetResult(response.success(), response.mode(),
                                           QString::fromStdString(response.message()));
                    qDebug(lcGrpcClient) << "workModeSetResult :" << response.success() << response.mode();
                } catch (const std::exception &e) {
                    emit workModeSetResult(false, false, QString::fromUtf8(e.what()));
                    handleRpcError("SetWorkMode", e.what());
                }
                watcher->deleteLater();
            });

    QFuture<fieldops::SetWorkModeResponse> future = QtConcurrent::run([stub, request]() -> fieldops::SetWorkModeResponse {
        fieldops::SetWorkModeResponse response;
        grpc::ClientContext context;
        context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(10));
        auto status = stub->SetWorkMode(&context, request, &response);
        if (!status.ok())
            throw std::runtime_error(status.error_message());
        return response;
    });

    watcher->setFuture(future);
}

// ─── Private slots ───────────────────────────────────────
void GrpcClientHandler::checkChannelState()
{
    std::shared_ptr<grpc::Channel> channel;
    {
        QMutexLocker lock(&m_stubMutex);
        channel = m_channel;
    }

    if (!channel || m_graceful.load()) {
        if (m_connected.load()) updateConnectionState(false, "Channel gone");
        return;
    }

    auto state = channel->GetState(false);
    bool isReady = (state == GRPC_CHANNEL_READY);
    if (isReady != m_connected.load()) {
        QString stateName;
        switch (state) {
            case GRPC_CHANNEL_IDLE: stateName = "IDLE"; break;
            case GRPC_CHANNEL_CONNECTING: stateName = "CONNECTING"; break;
            case GRPC_CHANNEL_READY: stateName = "READY"; break;
            case GRPC_CHANNEL_TRANSIENT_FAILURE: stateName = "TRANSIENT_FAILURE"; break;
            case GRPC_CHANNEL_SHUTDOWN: stateName = "SHUTDOWN"; break;
            default: stateName = "UNKNOWN";
        }
        updateConnectionState(isReady, isReady ? "Connected" : stateName);
    }

    // Если состояние не READY и нет активной попытки подключения, инициируем переподключение
    if (!isReady && !m_connecting.load() && !m_graceful.load()) {
        startReconnectTimer(2000); // через 2 секунды
    }
}

void GrpcClientHandler::onReconnectTimeout()
{
    if (m_graceful.load() || m_connecting.load()) return;
    {
        QMutexLocker lock(&m_stubMutex);
        if (m_channel) {
            auto state = m_channel->GetState(false);
            if (state == GRPC_CHANNEL_READY) {
                stopReconnectTimer();
                return;
            }
        }
    }
    qCInfo(lcGrpcClient) << "Reconnection attempt...";
    connectToServer();
}

// ─── Private helpers ─────────────────────────────────────
void GrpcClientHandler::updateConnectionState(bool connected, const QString &stateMsg)
{
    if (m_connected.load() != connected) {
        m_connected.store(connected);
        emit connectionStatusChanged(connected);
        if (!stateMsg.isEmpty())
            emit stateChanged(stateMsg);
        if (!connected && !m_graceful.load()) {
            qCInfo(lcGrpcClient) << "Connection lost, gRPC will retry automatically";
        }
    }
}

void GrpcClientHandler::startReconnectTimer(int delayMs)
{
    if (m_reconnectTimer->isActive()) return;
    if (m_graceful.load()) return;

    int delay = delayMs;
    // Если вызывают «дефолтно» (без явной задержки) — считаем экспоненциальный
    // backoff с джиттером, чтобы N клиентов не ломились на сервер одновременно.
    if (delayMs == 2000) {
        const int attempt = m_reconnectAttempt.fetch_add(1);
        long backoff = static_cast<long>(m_cfg.reconnectBaseMs);
        for (int i = 0; i < attempt && backoff < m_cfg.reconnectMaxMs; ++i)
            backoff *= 2;
        if (backoff > m_cfg.reconnectMaxMs)
            backoff = m_cfg.reconnectMaxMs;
        // Джиттер ±20%, но не меньше 200 мс.
        const double jitter = 0.8 + (QRandomGenerator::global()->bounded(400) / 1000.0); // 0.8..1.2
        delay = static_cast<int>(backoff * jitter);
        if (delay < 200) delay = 200;
    }

    qCDebug(lcGrpcClient) << "Starting reconnect timer with delay" << delay << "ms";
    m_reconnectTimer->start(delay);
}

void GrpcClientHandler::stopReconnectTimer()
{
    if (m_reconnectTimer->isActive()) {
        m_reconnectTimer->stop();
        qCDebug(lcGrpcClient) << "Reconnect timer stopped";
    }
}

std::shared_ptr<grpc::Channel> GrpcClientHandler::createChannel()
{
    grpc::ChannelArguments args;
    args.SetInt(GRPC_ARG_KEEPALIVE_TIME_MS, m_cfg.keepaliveTimeMs);
    args.SetInt(GRPC_ARG_KEEPALIVE_TIMEOUT_MS, m_cfg.keepaliveTimeoutMs);
    args.SetInt(GRPC_ARG_KEEPALIVE_PERMIT_WITHOUT_CALLS, m_cfg.keepalivePermitWithoutCalls ? 1 : 0);
    args.SetInt(GRPC_ARG_HTTP2_MIN_RECV_PING_INTERVAL_WITHOUT_DATA_MS, m_cfg.keepaliveTimeMs);
    args.SetInt(GRPC_ARG_HTTP2_MAX_PINGS_WITHOUT_DATA, 0);

    std::string target = m_cfg.address.toStdString() + ":" + std::to_string(m_cfg.port);
    auto creds = grpc::InsecureChannelCredentials();
    return grpc::CreateCustomChannel(target, creds, args);
}

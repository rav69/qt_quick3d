// ============================================================
// src/network/GrpcClientHandler.h
// ============================================================
#pragma once

#include <QObject>
#include <QTimer>
#include <QLoggingCategory>
#include <QStringList>
#include <QVariantList>
#include <QMutex>
#include <QAtomicInt>

#include <atomic>
#include <memory>
#include <thread>
#include <mutex>
#include <cstdint>

#include <grpcpp/grpcpp.h>
#include "../proto/protocol.grpc.pb.h"

Q_DECLARE_LOGGING_CATEGORY(lcGrpcClient)

struct ClientConfig {
    QString address = "192.9.192.5";
    quint16 port = 11175;
    QString logPrefix = "[GRPC-CLIENT]";

    int keepaliveTimeMs = 10000;
    int keepaliveTimeoutMs = 5000;
    bool keepalivePermitWithoutCalls = true;

    // ── Задел на будущее (читается из секций "reconnect"/"heartbeat").
    //    Сейчас напрямую не используется реконнект-логикой, но сохраняем,
    //    чтобы не терять значения из конфигурации.
    int reconnectBaseMs = 1000;
    int reconnectMaxMs = 30000;
    bool autoConnect = true;
    int heartbeatMs = 2000;
    int heartbeatTimeoutMs = 8000;
};

class GrpcClientHandler : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionStatusChanged)

public:
    explicit GrpcClientHandler(const ClientConfig &cfg = ClientConfig(),
                               QObject *parent = nullptr);
    ~GrpcClientHandler() override;

    bool isConnected() const { return m_connected.load(); }
    const ClientConfig &config() const { return m_cfg; }

    static ClientConfig loadConfig(const QString &path = "client_config.json");

public slots:
    void connectToServer();
    void disconnectFromServer();
    void sendGetGroupingFiles();
    void sendOpenFile(const QString &relPath);
    void sendSaveFile(const QString &relPath);
    void sendDeleteFile(const QString &relPath);
    void sendGetListCategories();
    void sendGetListTypesByCategory(const QString &category);

    // Режим работы: установка нового значения (команда; состояние придёт из WatchState).
    void sendSetWorkMode(bool mode);

signals:
    void connectionStatusChanged(bool connected);
    void stateChanged(const QString &state);
    void groupingFilesReceived(const QStringList &filePaths);
    void fileOpenResult(bool success, const QString &message);
    void fileDeleteResult(bool success, const QString &message);
    void fileSaveResult(bool success, const QString &message);   // задел: SaveFile пока не реализован
    void listCategoriesReceived(const QStringList &listCategories);
    void listTypesByCategoryReceived(const QStringList &listTypes);
    // Снимок состояния сервера, приходящий из WatchState (стрим).
    // workMode — текущий режим, version — монотонная версия снимка.
    void stateSnapshotReceived(bool workMode, quint64 version);
    // Результат установки режима работы (success, фактический режим, сообщение).
    void workModeSetResult(bool success, bool mode, const QString &message);

private slots:
    void checkChannelState();
    void onReconnectTimeout();

private:
    std::shared_ptr<grpc::Channel> createChannel();
    void updateConnectionState(bool connected, const QString &stateMsg = QString());
    void startReconnectTimer(int delayMs = 2000);
    void stopReconnectTimer();

    // Возвращает потокобезопасную копию стаба (shared_ptr). Может вернуть
    // пустой указатель, если стаб сейчас не инициализирован.
    std::shared_ptr<fieldops::FieldOpsService::Stub> stubSnapshot() const;

    // Общая обработка ошибочной ветки RPC-ответа.
    void handleRpcError(const QString &rpcName, const QString &what);

    // ── WatchState (server-streaming) ──
    // Запускает поток подписки на состояние. Идемпотентно: если уже запущен — ничего.
    void startWatch();
    // Останавливает поток подписки (TryCancel + join).
    void stopWatch();

    ClientConfig m_cfg;

    mutable QMutex m_stubMutex;                                 // защищает m_channel/m_stub
    std::shared_ptr<grpc::Channel> m_channel;
    std::shared_ptr<fieldops::FieldOpsService::Stub> m_stub;   // shared_ptr — можно копировать под mutex

    QTimer *m_stateTimer;
    QTimer *m_reconnectTimer;
    std::atomic<bool> m_connected{false};
    std::atomic<bool> m_graceful{false};
    std::atomic<bool> m_connecting{false};   // флаг, что идёт попытка подключения

    // ── Состояние watch-потока ──
    std::thread              m_watchThread;
    std::recursive_mutex     m_watchThreadMutex;  // владение m_watchThread (start/stop)
    std::atomic<bool>        m_watchStop{false};
    std::atomic<bool>        m_watchRunning{false};
    std::mutex               m_watchMutex;        // защищает m_watchCtx
    grpc::ClientContext     *m_watchCtx = nullptr; // для TryCancel из другого потока
    std::atomic<quint64>     m_lastVersion{0};    // отбрасываем устаревшие снимки (в рамках epoch)
    std::atomic<quint64>     m_lastEpoch{0};      // «поколение» сервера (меняется при рестарте)
    std::atomic<int>         m_reconnectAttempt{0}; // для экспоненциального backoff
};

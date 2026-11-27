// ============================================================
// src/core/main.cpp
// ============================================================

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QtWebEngine/QtWebEngine>
#include <QQmlContext>
#include <QSurfaceFormat>
#include <QDebug>
#include <QFile>

#include "../filesystem/VirtualFileTreeModel/VirtualFileTreeModel.h"
#include "../network/GrpcClientHandler.h"
//#include "../network/TcpClientConnectionHandler.h"
#include "../models/ModelProvider.h"
#include "../theme/Theme.h"

int main(int argc, char *argv[])
{
    // ── Settings OpenGL ───────────────────────────
    QSurfaceFormat format;
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setDepthBufferSize(24);
    format.setStencilBufferSize(8);
    format.setSamples(4);
    format.setSwapBehavior(QSurfaceFormat::DoubleBuffer);
    format.setRenderableType(QSurfaceFormat::OpenGL);
    QSurfaceFormat::setDefaultFormat(format);

    QtWebEngine::initialize();

    QGuiApplication app(argc, argv);

    QString cfgPath = QCoreApplication::applicationDirPath() + "/client_config.json";

    // ── GRPC Client Setup ──────────────────────────
    auto cfg = GrpcClientHandler::loadConfig(cfgPath);
    GrpcClientHandler grpcClient(cfg);
    VirtualFileTreeModel treeModel;

    QObject::connect(&grpcClient, &GrpcClientHandler::connectionStatusChanged,
        [cfg](bool connected) {
            if (connected)
                qInfo() << cfg.logPrefix << "[CONNECTED] Server connection established";
            else
                qWarning() << cfg.logPrefix << "[DISCONNECTED] Server connection lost";
        });
    QObject::connect(&grpcClient, &GrpcClientHandler::stateChanged,
        [cfg](const QString &state) {
            qDebug() << cfg.logPrefix << "State:" << state;
        });

    QObject::connect(&grpcClient, &GrpcClientHandler::groupingFilesReceived,
                     &treeModel, &VirtualFileTreeModel::setFilePaths);

    // ── TCP Client Setup ──────────────────────────
//    auto cfg = TcpClientConnectionHandler::loadConfig(cfgPath);
//    TcpClientConnectionHandler tcpClient(cfg);
//    VirtualFileTreeModel treeModel;

//    QObject::connect(&tcpClient, &TcpClientConnectionHandler::connectionStatusChanged,
//        [&cfg](bool connected) {
//            if (connected)
//                qInfo() << cfg.logPrefix << "[CONNECTED] Server connection established";
//            else
//                qWarning() << cfg.logPrefix << "[DISCONNECTED] Server connection lost";
//        });
//    QObject::connect(&tcpClient, &TcpClientConnectionHandler::stateChanged,
//        [&cfg](const QString &state) {
//            qDebug() << cfg.logPrefix << "State:" << state;
//        });
//    QObject::connect(&tcpClient, &TcpClientConnectionHandler::dataReceived,
//        [&cfg](const QByteArray &data) {
//            qDebug() << cfg.logPrefix << "Data received:" << data;
//        });
//    QObject::connect(&tcpClient, &TcpClientConnectionHandler::heartbeatLost,
//        [&cfg]() {
//            qCritical() << cfg.logPrefix << "[HEARTBEAT LOST] Server unreachable!";
//        });
//    QObject::connect(&tcpClient, &TcpClientConnectionHandler::groupingFilesReceived,
//                     &treeModel, &VirtualFileTreeModel::setFilePaths);

    QQmlApplicationEngine engine;
    ModelProvider modelProvider;
    // Theme зарегистрирован в QML как синглтон (QML_ELEMENT/QML_SINGLETON) через
    // Theme::create(). Отдельный экземпляр здесь не создаём — иначе получили бы
    // вторую, независимую тему, и setDarkMode из QML не влиял бы на C++-часть.
    engine.rootContext()->setContextProperty("virtualFileTreeModel", &treeModel);
    engine.rootContext()->setContextProperty("modelProvider", &modelProvider);
    engine.rootContext()->setContextProperty("grpcClient", &grpcClient);
//    engine.rootContext()->setContextProperty("tcpClient", &tcpClient);
    engine.load(QUrl(QStringLiteral("qrc:/qml/main.qml")));
    if (engine.rootObjects().isEmpty()) {
        qCritical() << "Failed to load QML";
        return -1;
    }

    return app.exec();
}


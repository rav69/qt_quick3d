// ============================================================
// src/models/ModelProvider.cpp
// ============================================================

#include "ModelProvider.h"
#include <QCoreApplication>
#include <QDir>
#include <QUrl>
#include <QFileInfo>
#include <QDebug>

ModelProvider::ModelProvider(QObject *parent) : QObject(parent) {}

QVariantList ModelProvider::getMeshUrls(const QString &modelName)
{
    if (m_meshCache.contains(modelName))
        return m_meshCache.value(modelName);

    // Build path: /path_to_exe/models/model_name/meshes
    QString dirPath = QCoreApplication::applicationDirPath() + "/models/" + modelName + "/meshes";
    QDir dir(dirPath);

    if (!dir.exists()) {
        qWarning() << "Папка модели не найдена:" << dirPath;
        m_meshCache.insert(modelName, QVariantList());
        return QVariantList();
    }

    // Find all .mesh files in this folder
    QFileInfoList files = dir.entryInfoList(QStringList() << "*.mesh", QDir::Files);
    QVariantList urls;

    for (const QFileInfo &file : files) {
        // QUrl::fromLocalFile works perfectly in Astra Linux
        urls.append(QUrl::fromLocalFile(file.absoluteFilePath()));
    }

    qDebug() << "Найдено" << urls.size() << "файлов .mesh для модели:" << modelName;
    m_meshCache.insert(modelName, urls);
    return urls;
}

QString ModelProvider::getMaterialQmlUrl(const QString &modelName)
{
    if (m_materialCache.contains(modelName))
        return m_materialCache.value(modelName);

    QString modelDirPath = QCoreApplication::applicationDirPath() + "/models/" + modelName;
    QDir modelDir(modelDirPath);

    if (!modelDir.exists()) {
        qWarning() << "Папка модели не найдена:" << modelDirPath;
        m_materialCache.insert(modelName, QString());
        return "";
    }

    QFileInfoList qmlFiles = modelDir.entryInfoList(QStringList() << "*.qml", QDir::Files);

    if (qmlFiles.isEmpty()) {
        qWarning() << "В папке модели не найдено ни одного .qml файла:" << modelDirPath;
        m_materialCache.insert(modelName, QString());
        return "";
    }

    if (qmlFiles.size() > 1) {
        qInfo() << "Найдено" << qmlFiles.size() << ".qml файлов. Используем первый:" << qmlFiles.first().fileName();
    }

    QString url = QUrl::fromLocalFile(qmlFiles.first().absoluteFilePath()).toString();
    m_materialCache.insert(modelName, url);
    return url;
}


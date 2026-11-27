#pragma once

#include <QObject>
#include <QVariantList>
#include <QHash>
#include <QString>

class ModelProvider : public QObject
{
    Q_OBJECT
public:
    explicit ModelProvider(QObject *parent = nullptr);

    Q_INVOKABLE QVariantList getMeshUrls(const QString &modelName);

    Q_INVOKABLE QString getMaterialQmlUrl(const QString &modelName);

private:
    // Кэш результатов сканирования ФС, чтобы не дёргать диск при каждом
    // создании карточки модели (SwipeView создаёт их пачками).
    QHash<QString, QVariantList> m_meshCache;
    QHash<QString, QString> m_materialCache;
};

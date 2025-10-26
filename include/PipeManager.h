#pragma once

#include <QObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMutex>
#include <QMap>
#include <QJsonObject>
#include <memory>

class PipeManager : public QObject {
    Q_OBJECT

public:
    explicit PipeManager(QObject* parent = nullptr);
    ~PipeManager();

    // Server operations
    bool startServer(const QString& serverName);
    void stopServer();
    bool isServerRunning() const;
    
    // Client operations
    bool connectToServer(const QString& serverName, const QString& clientId);
    void disconnectFromServer(const QString& clientId);
    bool isConnectedToServer(const QString& clientId) const;
    
    // Communication
    bool sendMessage(const QString& clientId, const QJsonObject& message);
    bool broadcastMessage(const QJsonObject& message);
    
    // Status
    QStringList getConnectedClients() const;
    int getClientCount() const;

signals:
    void clientConnected(const QString& clientId);
    void clientDisconnected(const QString& clientId);
    void messageReceived(const QString& clientId, const QJsonObject& message);
    void serverStarted(const QString& serverName);
    void serverStopped();

private slots:
    void onNewConnection();
    void onClientDisconnected();
    void onDataReceived();

private:
    QLocalServer* m_server;
    QMap<QString, QLocalSocket*> m_clients;
    QMap<QLocalSocket*, QString> m_socketToClient;
    mutable QMutex m_mutex;
    QString m_serverName;
    
    QString generateClientId() const;
    void processIncomingData(QLocalSocket* socket);
};

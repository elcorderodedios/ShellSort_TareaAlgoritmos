#ifndef PIPEMANAGER_H
#define PIPEMANAGER_H

#include <QObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QTcpServer>
#include <QTcpSocket>
#include <QMutex>
#include <QMap>
#include <QJsonObject>
#include <QJsonDocument>
#include <memory>

enum class CommunicationType {
    LOCAL_PIPE,
    TCP_SOCKET,
    UDP_SOCKET
};

struct ConnectionInfo {
    QString id;
    CommunicationType type;
    QObject* connection;
    bool isActive;
    qint64 lastActivity;
    int messagesSent;
    int messagesReceived;
};

class PipeManager : public QObject
{
    Q_OBJECT

private:
    QMap<QString, std::shared_ptr<ConnectionInfo>> m_connections;
    QLocalServer* m_localServer;
    QTcpServer* m_tcpServer;
    mutable QMutex m_connectionsMutex;
    bool m_serverRunning;
    int m_tcpPort;
    QString m_pipeName;

public:
    explicit PipeManager(QObject* parent = nullptr);
    ~PipeManager();

    // Server management
    bool startLocalServer(const QString& pipeName = "ProductionLineIPC");
    bool startTcpServer(int port = 12345);
    void stopServers();
    bool isServerRunning() const { return m_serverRunning; }
    
    // Client connections
    QString connectToLocalPipe(const QString& pipeName);
    QString connectToTcpServer(const QString& host, int port);
    void disconnectConnection(const QString& connectionId);
    void disconnectAll();
    
    // Message handling
    bool sendMessage(const QString& connectionId, const QJsonObject& message);
    bool broadcastMessage(const QJsonObject& message);
    
    // Connection management
    QStringList getActiveConnections() const;
    ConnectionInfo getConnectionInfo(const QString& connectionId) const;
    int getConnectionCount() const;
    
    // Statistics
    QJsonObject getStatistics() const;
    void resetStatistics();

signals:
    void newConnection(const QString& connectionId, CommunicationType type);
    void connectionClosed(const QString& connectionId);
    void messageReceived(const QString& connectionId, const QJsonObject& message);
    void errorOccurred(const QString& connectionId, const QString& error);
    void serverStarted(CommunicationType type);
    void serverStopped();

private slots:
    void onNewLocalConnection();
    void onNewTcpConnection();
    void onLocalSocketReadyRead();
    void onTcpSocketReadyRead();
    void onLocalSocketDisconnected();
    void onTcpSocketDisconnected();
    void onSocketError();

private:
    QString generateConnectionId(CommunicationType type);
    void addConnection(const QString& id, CommunicationType type, QObject* connection);
    void removeConnection(const QString& id);
    void updateConnectionActivity(const QString& id);
    QJsonObject parseMessage(const QByteArray& data);
    QByteArray formatMessage(const QJsonObject& message);
    std::shared_ptr<ConnectionInfo> findConnection(const QString& id) const;
    void cleanupConnection(std::shared_ptr<ConnectionInfo> info);
};

#endif // PIPEMANAGER_H

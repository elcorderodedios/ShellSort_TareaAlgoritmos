#include "pipemanager.h"
#include <QDebug>
#include <QJsonDocument>
#include <QDateTime>

PipeManager::PipeManager(QObject* parent)
    : QObject(parent)
    , m_localServer(nullptr)
    , m_tcpServer(nullptr)
    , m_serverRunning(false)
    , m_tcpPort(12345)
    , m_pipeName("ProductionLineIPC")
{
}

PipeManager::~PipeManager()
{
    stopServers();
    disconnectAll();
}

bool PipeManager::startLocalServer(const QString& pipeName)
{
    if (m_localServer) {
        stopServers();
    }
    
    m_pipeName = pipeName;
    m_localServer = new QLocalServer(this);
    
    // Remove any existing server with the same name
    QLocalServer::removeServer(pipeName);
    
    if (!m_localServer->listen(pipeName)) {
        qDebug() << "PipeManager: Failed to start local server:" << m_localServer->errorString();
        delete m_localServer;
        m_localServer = nullptr;
        return false;
    }
    
    connect(m_localServer, &QLocalServer::newConnection, 
            this, &PipeManager::onNewLocalConnection);
    
    m_serverRunning = true;
    emit serverStarted(CommunicationType::LOCAL_PIPE);
    
    qDebug() << "PipeManager: Local server started on pipe:" << pipeName;
    return true;
}

bool PipeManager::startTcpServer(int port)
{
    if (m_tcpServer) {
        delete m_tcpServer;
    }
    
    m_tcpPort = port;
    m_tcpServer = new QTcpServer(this);
    
    if (!m_tcpServer->listen(QHostAddress::Any, port)) {
        qDebug() << "PipeManager: Failed to start TCP server:" << m_tcpServer->errorString();
        delete m_tcpServer;
        m_tcpServer = nullptr;
        return false;
    }
    
    connect(m_tcpServer, &QTcpServer::newConnection,
            this, &PipeManager::onNewTcpConnection);
    
    m_serverRunning = true;
    emit serverStarted(CommunicationType::TCP_SOCKET);
    
    qDebug() << "PipeManager: TCP server started on port:" << port;
    return true;
}

void PipeManager::stopServers()
{
    if (m_localServer) {
        m_localServer->close();
        delete m_localServer;
        m_localServer = nullptr;
    }
    
    if (m_tcpServer) {
        m_tcpServer->close();
        delete m_tcpServer;
        m_tcpServer = nullptr;
    }
    
    m_serverRunning = false;
    emit serverStopped();
    
    qDebug() << "PipeManager: Servers stopped";
}

QString PipeManager::connectToLocalPipe(const QString& pipeName)
{
    QLocalSocket* socket = new QLocalSocket(this);
    socket->connectToServer(pipeName);
    
    if (!socket->waitForConnected(3000)) {
        qDebug() << "PipeManager: Failed to connect to local pipe:" << pipeName;
        socket->deleteLater();
        return QString();
    }
    
    QString connectionId = generateConnectionId(CommunicationType::LOCAL_PIPE);
    addConnection(connectionId, CommunicationType::LOCAL_PIPE, socket);
    
    connect(socket, &QLocalSocket::readyRead, this, &PipeManager::onLocalSocketReadyRead);
    connect(socket, &QLocalSocket::disconnected, this, &PipeManager::onLocalSocketDisconnected);
    connect(socket, QOverload<QLocalSocket::LocalSocketError>::of(&QLocalSocket::error),
            this, &PipeManager::onSocketError);
    
    qDebug() << "PipeManager: Connected to local pipe:" << pipeName << "ID:" << connectionId;
    return connectionId;
}

QString PipeManager::connectToTcpServer(const QString& host, int port)
{
    QTcpSocket* socket = new QTcpSocket(this);
    socket->connectToHost(host, port);
    
    if (!socket->waitForConnected(3000)) {
        qDebug() << "PipeManager: Failed to connect to TCP server:" << host << ":" << port;
        socket->deleteLater();
        return QString();
    }
    
    QString connectionId = generateConnectionId(CommunicationType::TCP_SOCKET);
    addConnection(connectionId, CommunicationType::TCP_SOCKET, socket);
    
    connect(socket, &QTcpSocket::readyRead, this, &PipeManager::onTcpSocketReadyRead);
    connect(socket, &QTcpSocket::disconnected, this, &PipeManager::onTcpSocketDisconnected);
    connect(socket, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
            this, &PipeManager::onSocketError);
    
    qDebug() << "PipeManager: Connected to TCP server:" << host << ":" << port << "ID:" << connectionId;
    return connectionId;
}

void PipeManager::disconnectConnection(const QString& connectionId)
{
    QMutexLocker locker(&m_connectionsMutex);
    
    auto info = findConnection(connectionId);
    if (!info) {
        return;
    }
    
    if (info->type == CommunicationType::LOCAL_PIPE) {
        QLocalSocket* socket = qobject_cast<QLocalSocket*>(info->connection);
        if (socket) {
            socket->disconnectFromServer();
        }
    } else if (info->type == CommunicationType::TCP_SOCKET) {
        QTcpSocket* socket = qobject_cast<QTcpSocket*>(info->connection);
        if (socket) {
            socket->disconnectFromHost();
        }
    }
    
    removeConnection(connectionId);
    
    qDebug() << "PipeManager: Disconnected connection:" << connectionId;
}

void PipeManager::disconnectAll()
{
    QMutexLocker locker(&m_connectionsMutex);
    
    QStringList connectionIds = m_connections.keys();
    locker.unlock();
    
    for (const QString& id : connectionIds) {
        disconnectConnection(id);
    }
}

bool PipeManager::sendMessage(const QString& connectionId, const QJsonObject& message)
{
    QMutexLocker locker(&m_connectionsMutex);
    
    auto info = findConnection(connectionId);
    if (!info || !info->isActive) {
        return false;
    }
    
    QByteArray data = formatMessage(message);
    
    bool success = false;
    if (info->type == CommunicationType::LOCAL_PIPE) {
        QLocalSocket* socket = qobject_cast<QLocalSocket*>(info->connection);
        if (socket && socket->state() == QLocalSocket::ConnectedState) {
            success = (socket->write(data) == data.size());
        }
    } else if (info->type == CommunicationType::TCP_SOCKET) {
        QTcpSocket* socket = qobject_cast<QTcpSocket*>(info->connection);
        if (socket && socket->state() == QAbstractSocket::ConnectedState) {
            success = (socket->write(data) == data.size());
        }
    }
    
    if (success) {
        info->messagesSent++;
        updateConnectionActivity(connectionId);
    }
    
    return success;
}

bool PipeManager::broadcastMessage(const QJsonObject& message)
{
    QMutexLocker locker(&m_connectionsMutex);
    
    bool anySuccess = false;
    for (const auto& info : m_connections) {
        if (info->isActive) {
            locker.unlock();
            bool success = sendMessage(info->id, message);
            anySuccess = anySuccess || success;
            locker.relock();
        }
    }
    
    return anySuccess;
}

QStringList PipeManager::getActiveConnections() const
{
    QMutexLocker locker(&m_connectionsMutex);
    
    QStringList activeConnections;
    for (const auto& info : m_connections) {
        if (info->isActive) {
            activeConnections.append(info->id);
        }
    }
    
    return activeConnections;
}

ConnectionInfo PipeManager::getConnectionInfo(const QString& connectionId) const
{
    QMutexLocker locker(&m_connectionsMutex);
    
    auto info = findConnection(connectionId);
    if (info) {
        return *info;
    }
    
    return ConnectionInfo(); // Return empty info
}

int PipeManager::getConnectionCount() const
{
    QMutexLocker locker(&m_connectionsMutex);
    return m_connections.size();
}

QJsonObject PipeManager::getStatistics() const
{
    QMutexLocker locker(&m_connectionsMutex);
    
    QJsonObject stats;
    stats["totalConnections"] = m_connections.size();
    stats["serverRunning"] = m_serverRunning;
    
    int activeCount = 0;
    int totalMessagesSent = 0;
    int totalMessagesReceived = 0;
    
    for (const auto& info : m_connections) {
        if (info->isActive) {
            activeCount++;
        }
        totalMessagesSent += info->messagesSent;
        totalMessagesReceived += info->messagesReceived;
    }
    
    stats["activeConnections"] = activeCount;
    stats["totalMessagesSent"] = totalMessagesSent;
    stats["totalMessagesReceived"] = totalMessagesReceived;
    
    return stats;
}

void PipeManager::resetStatistics()
{
    QMutexLocker locker(&m_connectionsMutex);
    
    for (auto& info : m_connections) {
        info->messagesSent = 0;
        info->messagesReceived = 0;
    }
}

void PipeManager::onNewLocalConnection()
{
    if (!m_localServer) {
        return;
    }
    
    QLocalSocket* socket = m_localServer->nextPendingConnection();
    if (!socket) {
        return;
    }
    
    QString connectionId = generateConnectionId(CommunicationType::LOCAL_PIPE);
    addConnection(connectionId, CommunicationType::LOCAL_PIPE, socket);
    
    connect(socket, &QLocalSocket::readyRead, this, &PipeManager::onLocalSocketReadyRead);
    connect(socket, &QLocalSocket::disconnected, this, &PipeManager::onLocalSocketDisconnected);
    connect(socket, QOverload<QLocalSocket::LocalSocketError>::of(&QLocalSocket::error),
            this, &PipeManager::onSocketError);
    
    emit newConnection(connectionId, CommunicationType::LOCAL_PIPE);
    
    qDebug() << "PipeManager: New local connection:" << connectionId;
}

void PipeManager::onNewTcpConnection()
{
    if (!m_tcpServer) {
        return;
    }
    
    QTcpSocket* socket = m_tcpServer->nextPendingConnection();
    if (!socket) {
        return;
    }
    
    QString connectionId = generateConnectionId(CommunicationType::TCP_SOCKET);
    addConnection(connectionId, CommunicationType::TCP_SOCKET, socket);
    
    connect(socket, &QTcpSocket::readyRead, this, &PipeManager::onTcpSocketReadyRead);
    connect(socket, &QTcpSocket::disconnected, this, &PipeManager::onTcpSocketDisconnected);
    connect(socket, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
            this, &PipeManager::onSocketError);
    
    emit newConnection(connectionId, CommunicationType::TCP_SOCKET);
    
    qDebug() << "PipeManager: New TCP connection:" << connectionId;
}

void PipeManager::onLocalSocketReadyRead()
{
    QLocalSocket* socket = qobject_cast<QLocalSocket*>(sender());
    if (!socket) {
        return;
    }
    
    QMutexLocker locker(&m_connectionsMutex);
    
    auto info = findConnection(socket);
    if (!info) {
        return;
    }
    
    QByteArray data = socket->readAll();
    QJsonObject message = parseMessage(data);
    
    if (!message.isEmpty()) {
        info->messagesReceived++;
        updateConnectionActivity(info->id);
        
        locker.unlock();
        emit messageReceived(info->id, message);
    }
}

void PipeManager::onTcpSocketReadyRead()
{
    QTcpSocket* socket = qobject_cast<QTcpSocket*>(sender());
    if (!socket) {
        return;
    }
    
    QMutexLocker locker(&m_connectionsMutex);
    
    auto info = findConnection(socket);
    if (!info) {
        return;
    }
    
    QByteArray data = socket->readAll();
    QJsonObject message = parseMessage(data);
    
    if (!message.isEmpty()) {
        info->messagesReceived++;
        updateConnectionActivity(info->id);
        
        locker.unlock();
        emit messageReceived(info->id, message);
    }
}

void PipeManager::onLocalSocketDisconnected()
{
    QLocalSocket* socket = qobject_cast<QLocalSocket*>(sender());
    if (!socket) {
        return;
    }
    
    QMutexLocker locker(&m_connectionsMutex);
    
    auto info = findConnection(socket);
    if (info) {
        QString connectionId = info->id;
        locker.unlock();
        
        emit connectionClosed(connectionId);
        removeConnection(connectionId);
        
        qDebug() << "PipeManager: Local socket disconnected:" << connectionId;
    }
    
    socket->deleteLater();
}

void PipeManager::onTcpSocketDisconnected()
{
    QTcpSocket* socket = qobject_cast<QTcpSocket*>(sender());
    if (!socket) {
        return;
    }
    
    QMutexLocker locker(&m_connectionsMutex);
    
    auto info = findConnection(socket);
    if (info) {
        QString connectionId = info->id;
        locker.unlock();
        
        emit connectionClosed(connectionId);
        removeConnection(connectionId);
        
        qDebug() << "PipeManager: TCP socket disconnected:" << connectionId;
    }
    
    socket->deleteLater();
}

void PipeManager::onSocketError()
{
    QObject* obj = sender();
    if (!obj) {
        return;
    }
    
    QMutexLocker locker(&m_connectionsMutex);
    
    auto info = findConnection(obj);
    if (info) {
        QString error = "Socket error occurred";
        
        if (info->type == CommunicationType::LOCAL_PIPE) {
            QLocalSocket* socket = qobject_cast<QLocalSocket*>(obj);
            if (socket) {
                error = socket->errorString();
            }
        } else if (info->type == CommunicationType::TCP_SOCKET) {
            QTcpSocket* socket = qobject_cast<QTcpSocket*>(obj);
            if (socket) {
                error = socket->errorString();
            }
        }
        
        locker.unlock();
        emit errorOccurred(info->id, error);
        
        qDebug() << "PipeManager: Socket error for" << info->id << ":" << error;
    }
}

QString PipeManager::generateConnectionId(CommunicationType type)
{
    QString prefix;
    switch (type) {
    case CommunicationType::LOCAL_PIPE:
        prefix = "PIPE";
        break;
    case CommunicationType::TCP_SOCKET:
        prefix = "TCP";
        break;
    case CommunicationType::UDP_SOCKET:
        prefix = "UDP";
        break;
    }
    
    qint64 timestamp = QDateTime::currentMSecsSinceEpoch();
    static int counter = 0;
    
    return QString("%1_%2_%3").arg(prefix).arg(timestamp).arg(++counter);
}

void PipeManager::addConnection(const QString& id, CommunicationType type, QObject* connection)
{
    auto info = std::make_shared<ConnectionInfo>();
    info->id = id;
    info->type = type;
    info->connection = connection;
    info->isActive = true;
    info->lastActivity = QDateTime::currentMSecsSinceEpoch();
    info->messagesSent = 0;
    info->messagesReceived = 0;
    
    m_connections[id] = info;
}

void PipeManager::removeConnection(const QString& id)
{
    QMutexLocker locker(&m_connectionsMutex);
    
    auto it = m_connections.find(id);
    if (it != m_connections.end()) {
        cleanupConnection(it.value());
        m_connections.erase(it);
    }
}

void PipeManager::updateConnectionActivity(const QString& id)
{
    auto info = findConnection(id);
    if (info) {
        info->lastActivity = QDateTime::currentMSecsSinceEpoch();
    }
}

QJsonObject PipeManager::parseMessage(const QByteArray& data)
{
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(data, &error);
    
    if (error.error != QJsonParseError::NoError) {
        qDebug() << "PipeManager: JSON parse error:" << error.errorString();
        return QJsonObject();
    }
    
    return doc.object();
}

QByteArray PipeManager::formatMessage(const QJsonObject& message)
{
    QJsonDocument doc(message);
    return doc.toJson(QJsonDocument::Compact) + "\n";
}

std::shared_ptr<ConnectionInfo> PipeManager::findConnection(const QString& id) const
{
    auto it = m_connections.find(id);
    return (it != m_connections.end()) ? it.value() : nullptr;
}

std::shared_ptr<ConnectionInfo> PipeManager::findConnection(QObject* connection) const
{
    for (const auto& info : m_connections) {
        if (info->connection == connection) {
            return info;
        }
    }
    return nullptr;
}

void PipeManager::cleanupConnection(std::shared_ptr<ConnectionInfo> info)
{
    if (!info || !info->connection) {
        return;
    }
    
    info->connection->deleteLater();
    info->isActive = false;
}

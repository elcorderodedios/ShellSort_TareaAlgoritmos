#include "PipeManager.h"
#include <QMutexLocker>
#include <QJsonDocument>
#include <QUuid>
#include <QDebug>

PipeManager::PipeManager(QObject* parent)
    : QObject(parent), m_server(nullptr) {
}

PipeManager::~PipeManager() {
    stopServer();
}

bool PipeManager::startServer(const QString& serverName) {
    QMutexLocker locker(&m_mutex);
    
    if (m_server && m_server->isListening()) {
        qWarning() << "Server is already running";
        return false;
    }
    
    if (m_server) {
        delete m_server;
    }
    
    m_server = new QLocalServer(this);
    connect(m_server, &QLocalServer::newConnection, this, &PipeManager::onNewConnection);
    
    // Remove any existing server with the same name
    QLocalServer::removeServer(serverName);
    
    if (!m_server->listen(serverName)) {
        qCritical() << "Failed to start server:" << m_server->errorString();
        delete m_server;
        m_server = nullptr;
        return false;
    }
    
    m_serverName = serverName;
    qDebug() << "Server started:" << serverName;
    emit serverStarted(serverName);
    
    return true;
}

void PipeManager::stopServer() {
    QMutexLocker locker(&m_mutex);
    
    if (!m_server) return;
    
    // Disconnect all clients
    for (auto it = m_clients.begin(); it != m_clients.end(); ++it) {
        it.value()->disconnectFromServer();
        it.value()->deleteLater();
    }
    m_clients.clear();
    m_socketToClient.clear();
    
    // Close server
    m_server->close();
    QLocalServer::removeServer(m_serverName);
    
    delete m_server;
    m_server = nullptr;
    
    qDebug() << "Server stopped:" << m_serverName;
    emit serverStopped();
}

bool PipeManager::isServerRunning() const {
    QMutexLocker locker(&m_mutex);
    return m_server && m_server->isListening();
}

bool PipeManager::connectToServer(const QString& serverName, const QString& clientId) {
    QMutexLocker locker(&m_mutex);
    
    if (m_clients.contains(clientId)) {
        qWarning() << "Client" << clientId << "is already connected";
        return false;
    }
    
    QLocalSocket* socket = new QLocalSocket();
    socket->connectToServer(serverName);
    
    if (!socket->waitForConnected(3000)) {
        qCritical() << "Failed to connect to server" << serverName << ":" << socket->errorString();
        delete socket;
        return false;
    }
    
    connect(socket, &QLocalSocket::disconnected, this, &PipeManager::onClientDisconnected);
    connect(socket, &QLocalSocket::readyRead, this, &PipeManager::onDataReceived);
    
    m_clients[clientId] = socket;
    m_socketToClient[socket] = clientId;
    
    qDebug() << "Client" << clientId << "connected to server" << serverName;
    emit clientConnected(clientId);
    
    return true;
}

void PipeManager::disconnectFromServer(const QString& clientId) {
    QMutexLocker locker(&m_mutex);
    
    auto it = m_clients.find(clientId);
    if (it == m_clients.end()) return;
    
    QLocalSocket* socket = it.value();
    m_socketToClient.remove(socket);
    m_clients.erase(it);
    
    socket->disconnectFromServer();
    socket->deleteLater();
    
    qDebug() << "Client" << clientId << "disconnected";
    emit clientDisconnected(clientId);
}

bool PipeManager::isConnectedToServer(const QString& clientId) const {
    QMutexLocker locker(&m_mutex);
    
    auto it = m_clients.find(clientId);
    if (it == m_clients.end()) return false;
    
    return it.value()->state() == QLocalSocket::ConnectedState;
}

bool PipeManager::sendMessage(const QString& clientId, const QJsonObject& message) {
    QMutexLocker locker(&m_mutex);
    
    auto it = m_clients.find(clientId);
    if (it == m_clients.end()) {
        qWarning() << "Client" << clientId << "not found";
        return false;
    }
    
    QLocalSocket* socket = it.value();
    if (socket->state() != QLocalSocket::ConnectedState) {
        qWarning() << "Client" << clientId << "is not connected";
        return false;
    }
    
    QJsonDocument doc(message);
    QByteArray data = doc.toJson(QJsonDocument::Compact) + "\n";
    
    qint64 bytesWritten = socket->write(data);
    socket->flush();
    
    if (bytesWritten == -1) {
        qCritical() << "Failed to send message to client" << clientId << ":" << socket->errorString();
        return false;
    }
    
    return true;
}

bool PipeManager::broadcastMessage(const QJsonObject& message) {
    QMutexLocker locker(&m_mutex);
    
    if (m_clients.isEmpty()) {
        qDebug() << "No clients to broadcast to";
        return true;
    }
    
    QJsonDocument doc(message);
    QByteArray data = doc.toJson(QJsonDocument::Compact) + "\n";
    
    bool allSuccess = true;
    for (auto it = m_clients.begin(); it != m_clients.end(); ++it) {
        QLocalSocket* socket = it.value();
        if (socket->state() == QLocalSocket::ConnectedState) {
            qint64 bytesWritten = socket->write(data);
            socket->flush();
            
            if (bytesWritten == -1) {
                qWarning() << "Failed to send broadcast message to client" << it.key();
                allSuccess = false;
            }
        }
    }
    
    return allSuccess;
}

QStringList PipeManager::getConnectedClients() const {
    QMutexLocker locker(&m_mutex);
    
    QStringList connectedClients;
    for (auto it = m_clients.begin(); it != m_clients.end(); ++it) {
        if (it.value()->state() == QLocalSocket::ConnectedState) {
            connectedClients.append(it.key());
        }
    }
    
    return connectedClients;
}

int PipeManager::getClientCount() const {
    QMutexLocker locker(&m_mutex);
    return m_clients.size();
}

void PipeManager::onNewConnection() {
    if (!m_server) return;
    
    while (m_server->hasPendingConnections()) {
        QLocalSocket* socket = m_server->nextPendingConnection();
        
        connect(socket, &QLocalSocket::disconnected, this, &PipeManager::onClientDisconnected);
        connect(socket, &QLocalSocket::readyRead, this, &PipeManager::onDataReceived);
        
        QString clientId = generateClientId();
        
        {
            QMutexLocker locker(&m_mutex);
            m_clients[clientId] = socket;
            m_socketToClient[socket] = clientId;
        }
        
        qDebug() << "New client connected:" << clientId;
        emit clientConnected(clientId);
    }
}

void PipeManager::onClientDisconnected() {
    QLocalSocket* socket = qobject_cast<QLocalSocket*>(sender());
    if (!socket) return;
    
    QMutexLocker locker(&m_mutex);
    
    auto it = m_socketToClient.find(socket);
    if (it == m_socketToClient.end()) return;
    
    QString clientId = it.value();
    m_socketToClient.erase(it);
    m_clients.remove(clientId);
    
    qDebug() << "Client disconnected:" << clientId;
    emit clientDisconnected(clientId);
    
    socket->deleteLater();
}

void PipeManager::onDataReceived() {
    QLocalSocket* socket = qobject_cast<QLocalSocket*>(sender());
    if (!socket) return;
    
    processIncomingData(socket);
}

QString PipeManager::generateClientId() const {
    return QString("Client_%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces).left(8));
}

void PipeManager::processIncomingData(QLocalSocket* socket) {
    QMutexLocker locker(&m_mutex);
    
    auto it = m_socketToClient.find(socket);
    if (it == m_socketToClient.end()) return;
    
    QString clientId = it.value();
    
    while (socket->canReadLine()) {
        QByteArray data = socket->readLine();
        data = data.trimmed();
        
        if (data.isEmpty()) continue;
        
        QJsonParseError error;
        QJsonDocument doc = QJsonDocument::fromJson(data, &error);
        
        if (error.error != QJsonParseError::NoError) {
            qWarning() << "JSON parse error from client" << clientId << ":" << error.errorString();
            continue;
        }
        
        if (!doc.isObject()) {
            qWarning() << "Invalid JSON object from client" << clientId;
            continue;
        }
        
        QJsonObject message = doc.object();
        locker.unlock();
        emit messageReceived(clientId, message);
        locker.relock();
    }
}

#include "PipeManager.moc"

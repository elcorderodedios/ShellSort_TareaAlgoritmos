#include "buffer.h"
#include <QMutexLocker>
#include <QDebug>

Buffer::Buffer(const QString& name, int capacity, QObject* parent)
    : QObject(parent)
    , m_semaphore(capacity)
    , m_capacity(capacity)
    , m_name(name)
    , m_active(true)
{
}

Buffer::~Buffer()
{
    clear();
}

void Buffer::enqueue(std::shared_ptr<Product> product)
{
    if (!m_active) {
        return;
    }
    
    // Wait for space in buffer
    m_semaphore.acquire();
    
    {
        QMutexLocker locker(&m_mutex);
        
        if (!m_active) {
            m_semaphore.release();
            return;
        }
        
        m_queue.enqueue(product);
        
        // Connect to product signals if needed
        if (product) {
            connect(product.get(), &Product::stateChanged, 
                    this, &Buffer::onProductStateChanged, 
                    Qt::UniqueConnection);
        }
        
        emit productEnqueued(product ? product->getId() : "null");
        
        if (isFull()) {
            emit bufferFull();
        }
    }
    
    m_notEmpty.wakeOne();
    emitStatusChanged();
}

std::shared_ptr<Product> Buffer::dequeue()
{
    QMutexLocker locker(&m_mutex);
    
    while (m_queue.isEmpty() && m_active) {
        m_notEmpty.wait(&m_mutex);
    }
    
    if (!m_active) {
        return nullptr;
    }
    
    auto product = m_queue.dequeue();
    m_semaphore.release();
    
    if (product) {
        emit productDequeued(product->getId());
    }
    
    if (isEmpty()) {
        emit bufferEmpty();
    }
    
    emitStatusChanged();
    return product;
}

std::shared_ptr<Product> Buffer::dequeue(int timeoutMs)
{
    QMutexLocker locker(&m_mutex);
    
    if (m_queue.isEmpty() && m_active) {
        if (!m_notEmpty.wait(&m_mutex, timeoutMs)) {
            return nullptr; // Timeout
        }
    }
    
    if (!m_active || m_queue.isEmpty()) {
        return nullptr;
    }
    
    auto product = m_queue.dequeue();
    m_semaphore.release();
    
    if (product) {
        emit productDequeued(product->getId());
    }
    
    if (isEmpty()) {
        emit bufferEmpty();
    }
    
    emitStatusChanged();
    return product;
}

bool Buffer::tryEnqueue(std::shared_ptr<Product> product)
{
    if (!m_active) {
        return false;
    }
    
    if (!m_semaphore.tryAcquire()) {
        return false; // Buffer is full
    }
    
    {
        QMutexLocker locker(&m_mutex);
        
        if (!m_active) {
            m_semaphore.release();
            return false;
        }
        
        m_queue.enqueue(product);
        
        if (product) {
            connect(product.get(), &Product::stateChanged, 
                    this, &Buffer::onProductStateChanged, 
                    Qt::UniqueConnection);
            emit productEnqueued(product->getId());
        }
        
        if (isFull()) {
            emit bufferFull();
        }
    }
    
    m_notEmpty.wakeOne();
    emitStatusChanged();
    return true;
}

std::shared_ptr<Product> Buffer::tryDequeue()
{
    QMutexLocker locker(&m_mutex);
    
    if (m_queue.isEmpty() || !m_active) {
        return nullptr;
    }
    
    auto product = m_queue.dequeue();
    m_semaphore.release();
    
    if (product) {
        emit productDequeued(product->getId());
    }
    
    if (isEmpty()) {
        emit bufferEmpty();
    }
    
    emitStatusChanged();
    return product;
}

int Buffer::size() const
{
    QMutexLocker locker(&m_mutex);
    return m_queue.size();
}

bool Buffer::isEmpty() const
{
    QMutexLocker locker(&m_mutex);
    return m_queue.isEmpty();
}

bool Buffer::isFull() const
{
    QMutexLocker locker(&m_mutex);
    return m_queue.size() >= m_capacity;
}

void Buffer::clear()
{
    QMutexLocker locker(&m_mutex);
    m_queue.clear();
    
    // Release all waiting threads
    m_notEmpty.wakeAll();
    m_notFull.wakeAll();
    
    emitStatusChanged();
}

void Buffer::setActive(bool active)
{
    QMutexLocker locker(&m_mutex);
    m_active = active;
    
    if (!active) {
        // Wake up all waiting threads so they can exit
        m_notEmpty.wakeAll();
        m_notFull.wakeAll();
    }
    
    emitStatusChanged();
}

bool Buffer::isActive() const
{
    QMutexLocker locker(&m_mutex);
    return m_active;
}

int Buffer::getWaitingCount() const
{
    // This is an approximation - actual implementation depends on Qt internals
    return 0;
}

double Buffer::getUtilizationRate() const
{
    QMutexLocker locker(&m_mutex);
    return static_cast<double>(m_queue.size()) / m_capacity;
}

void Buffer::onProductStateChanged()
{
    emitStatusChanged();
}

void Buffer::emitStatusChanged()
{
    emit statusChanged();
}

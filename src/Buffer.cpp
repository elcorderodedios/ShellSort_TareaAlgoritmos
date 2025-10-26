#include "Buffer.h"
#include <QMutexLocker>

Buffer::Buffer(int maxSize) 
    : m_maxSize(maxSize), m_totalEnqueued(0), m_totalDequeued(0),
      m_available(0), m_space(maxSize) {
}

void Buffer::enqueue(std::shared_ptr<Product> product) {
    if (!product) return;
    
    // Acquire space (blocks if buffer is full)
    m_space.acquire();
    
    {
        QMutexLocker locker(&m_mutex);
        m_queue.enqueue(product);
        m_totalEnqueued++;
    }
    
    // Signal that an item is available
    m_available.release();
    m_notEmpty.wakeOne();
}

std::shared_ptr<Product> Buffer::dequeue() {
    // Acquire available item (blocks if buffer is empty)
    m_available.acquire();
    
    std::shared_ptr<Product> product;
    {
        QMutexLocker locker(&m_mutex);
        if (!m_queue.isEmpty()) {
            product = m_queue.dequeue();
            m_totalDequeued++;
        }
    }
    
    // Signal that space is available
    m_space.release();
    m_notFull.wakeOne();
    
    return product;
}

std::shared_ptr<Product> Buffer::tryDequeue(int timeoutMs) {
    // Try to acquire available item with timeout
    if (!m_available.tryAcquire(1, timeoutMs)) {
        return nullptr; // Timeout occurred
    }
    
    std::shared_ptr<Product> product;
    {
        QMutexLocker locker(&m_mutex);
        if (!m_queue.isEmpty()) {
            product = m_queue.dequeue();
            m_totalDequeued++;
        }
    }
    
    // Signal that space is available
    m_space.release();
    m_notFull.wakeOne();
    
    return product;
}

int Buffer::size() const {
    QMutexLocker locker(&m_mutex);
    return m_queue.size();
}

bool Buffer::isEmpty() const {
    QMutexLocker locker(&m_mutex);
    return m_queue.isEmpty();
}

bool Buffer::isFull() const {
    QMutexLocker locker(&m_mutex);
    return m_queue.size() >= m_maxSize;
}

void Buffer::clear() {
    QMutexLocker locker(&m_mutex);
    
    // Reset semaphores
    int currentSize = m_queue.size();
    m_queue.clear();
    
    // Adjust semaphores to reflect the cleared state
    m_available.tryAcquire(m_available.available());
    m_space.release(currentSize);
    
    // Wake up any waiting threads
    m_notFull.wakeAll();
}

void Buffer::setMaxSize(int newSize) {
    QMutexLocker locker(&m_mutex);
    
    if (newSize <= 0) return;
    
    int oldSize = m_maxSize;
    m_maxSize = newSize;
    
    // Adjust space semaphore
    int sizeDiff = newSize - oldSize;
    if (sizeDiff > 0) {
        m_space.release(sizeDiff);
        m_notFull.wakeAll();
    } else if (sizeDiff < 0) {
        // Try to acquire the excess space
        m_space.tryAcquire(-sizeDiff);
    }
}

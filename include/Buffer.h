#pragma once

#include <QQueue>
#include <QMutex>
#include <QWaitCondition>
#include <QSemaphore>
#include <memory>
#include "Product.h"

class Buffer {
public:
    Buffer(int maxSize = 10);
    ~Buffer() = default;

    // Thread-safe operations
    void enqueue(std::shared_ptr<Product> product);
    std::shared_ptr<Product> dequeue();
    std::shared_ptr<Product> tryDequeue(int timeoutMs = 1000);
    
    // Status information
    int size() const;
    int maxSize() const { return m_maxSize; }
    bool isEmpty() const;
    bool isFull() const;
    
    // Control operations
    void clear();
    void setMaxSize(int newSize);
    
    // Statistics
    int getTotalEnqueued() const { return m_totalEnqueued; }
    int getTotalDequeued() const { return m_totalDequeued; }

private:
    mutable QMutex m_mutex;
    QWaitCondition m_notEmpty;
    QWaitCondition m_notFull;
    QSemaphore m_available;
    QSemaphore m_space;
    
    QQueue<std::shared_ptr<Product>> m_queue;
    int m_maxSize;
    int m_totalEnqueued;
    int m_totalDequeued;
};

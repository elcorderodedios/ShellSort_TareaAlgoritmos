#ifndef BUFFER_H
#define BUFFER_H

#include <QObject>
#include <QQueue>
#include <QMutex>
#include <QWaitCondition>
#include <QSemaphore>
#include <memory>
#include "product.h"

class Buffer : public QObject
{
    Q_OBJECT

private:
    QQueue<std::shared_ptr<Product>> m_queue;
    mutable QMutex m_mutex;
    QWaitCondition m_notEmpty;
    QWaitCondition m_notFull;
    QSemaphore m_semaphore;
    int m_capacity;
    QString m_name;
    bool m_active;

public:
    explicit Buffer(const QString& name, int capacity = 10, QObject* parent = nullptr);
    ~Buffer();

    // Basic operations
    void enqueue(std::shared_ptr<Product> product);
    std::shared_ptr<Product> dequeue();
    std::shared_ptr<Product> dequeue(int timeoutMs);
    
    // Non-blocking operations
    bool tryEnqueue(std::shared_ptr<Product> product);
    std::shared_ptr<Product> tryDequeue();
    
    // Status methods
    int size() const;
    int capacity() const { return m_capacity; }
    bool isEmpty() const;
    bool isFull() const;
    QString getName() const { return m_name; }
    
    // Control methods
    void clear();
    void setActive(bool active);
    bool isActive() const;
    
    // Statistics
    int getWaitingCount() const;
    double getUtilizationRate() const;

signals:
    void productEnqueued(const QString& productId);
    void productDequeued(const QString& productId);
    void bufferFull();
    void bufferEmpty();
    void statusChanged();

private slots:
    void onProductStateChanged();

private:
    void emitStatusChanged();
};

#endif // BUFFER_H

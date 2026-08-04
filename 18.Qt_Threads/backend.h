#ifndef BACKEND_H
#define BACKEND_H

#include <QObject>
#include <QThread>
#include "worker.h"

class Backend : public QObject
{
    Q_OBJECT

    Q_PROPERTY(int progress READ progress NOTIFY progressChanged)

public:
    explicit Backend(QObject *parent = nullptr);
    ~Backend();

    int progress() const;

public slots:
    void start();

signals:
    void progressChanged();

private:
    Worker m_worker;
    QThread m_thread;
    int m_progress = 0;
};

#endif

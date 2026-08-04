#include "backend.h"

Backend::Backend(QObject *parent)
    : QObject(parent)
{
    m_worker.moveToThread(&m_thread);

    connect(&m_thread,
            &QThread::started,
            &m_worker,
            &Worker::doWork);

    connect(&m_worker,
            &Worker::progressChanged,
            this,
            [this](int value)
            {
                m_progress = value;
                emit progressChanged();
            });

    connect(&m_worker,
            &Worker::finished,
            &m_thread,
            &QThread::quit);
}

Backend::~Backend()
{
    m_thread.quit();
    m_thread.wait();
}

int Backend::progress() const
{
    return m_progress;
}

void Backend::start()
{
    m_thread.start();
}

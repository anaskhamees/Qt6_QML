#include "worker.h"
#include <QThread>

Worker::Worker(QObject *parent)
    : QObject(parent)
{
}

void Worker::doWork()
{
    for (int i = 1; i <= 10; i++) {

        QThread::sleep(1);

        emit progressChanged(i);
    }

    emit finished();
}

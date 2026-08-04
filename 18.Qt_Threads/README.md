# Qt/QML Threading Guide

A comprehensive guide to threading in Qt and QML.

---

# Table of Contents

1. Why Threads?
2. What is a Thread?
3. The Main GUI Thread
4. Event Loop
5. QObject Thread Affinity
6. QThread
7. Worker Object Pattern 
8. Signals & Slots Across Threads
9. Connection Types
10. Updating QML from Threads
11. moveToThread()
12. Common Mistakes
13. Complete Example
14. Best Practices
15. Interview Questions

---

# Why Threads?

Modern applications perform many tasks simultaneously.

Examples:

- Download files
- Read from network sockets
- Decode videos
- Database operations
- Image processing
- AI inference
- Audio playback
- Sensor communication

Imagine pressing a button that starts downloading a 2GB file.

If everything happens in one thread:

```

User clicks button
↓
Download starts
↓
GUI waits...
↓
Window freezes

```

The application becomes unresponsive.

Instead:

```

GUI Thread
↓

User Interface

Worker Thread
↓

Download File

```

The UI remains responsive while the background work continues.

---

# What is a Thread?

A thread is an independent execution path inside a process.

A single application may have many threads.

```

Application
│
├── GUI Thread
├── Worker Thread
├── Audio Thread
├── Network Thread

```

Each thread has:

- its own stack
- its own instruction pointer
- its own execution flow

Threads share:

- heap memory
- global variables
- resources

This sharing makes communication possible but also introduces synchronization problems.

---

# The Main GUI Thread

Every Qt application starts with one thread.

```

int main(...)
{
QGuiApplication app(argc, argv);

    return app.exec();

}

```

This thread is called:

- GUI Thread
- Main Thread

It is responsible for:

- drawing windows
- painting widgets
- rendering QML
- processing mouse events
- processing keyboard events
- animations
- timers

**Only the GUI thread may modify the user interface.**

Never update QML items from worker threads.

---

# Event Loop

Qt applications are event-driven.

The event loop continuously processes events.

```

app.exec()

↓

while(true)
{
wait for event

    process event

}

```

Examples of events:

- mouse click
- key press
- timer timeout
- signal delivery
- queued function call
- network event

Without the event loop:

- timers never fire
- queued signals never execute
- deleteLater() never works

---

# QObject Thread Affinity

Every QObject belongs to exactly one thread.

This is called **Thread Affinity**.

```

QObject
│
└── thread()

↓

GUI Thread

```

You can query it:

```cpp
QObject* object = new QObject;

qDebug() << object->thread();
```

Initially,

every QObject belongs to the thread where it was created.

Example:

```cpp
Worker* worker = new Worker;
```

Created inside main()

↓

Affinity:

```
GUI Thread
```

---

## Why Thread Affinity Exists

Qt needs to know:

> Which thread should execute queued events, timers, and queued signal-slot invocations?

The answer is:

**The thread that owns the QObject.**

Thread affinity determines where Qt delivers:

- queued signals
- posted events
- timers
- deleteLater()

---

## Thread Affinity ≠ Execution Thread

This is one of the most common interview questions.

Suppose:

```cpp
worker->moveToThread(workerThread);
```

Then:

```cpp
worker->print();
```

This executes immediately in the caller's thread.

It does **NOT** automatically switch to workerThread.

Thread affinity only affects operations that go through Qt's event system.

---

# QThread

QThread represents an operating system thread.

```

GUI Thread

↓

QThread

↓

OS Thread

```

Important:

**QThread is NOT the work itself.**

It manages a thread.

Your work should live inside a QObject.

---

# Worker Object Pattern ⭐

This is the recommended Qt design.

```

GUI Thread

↓

Controller

↓

Signal

↓

Worker Object

↓

Worker Thread

```

Example:

```cpp
class Worker : public QObject
{
    Q_OBJECT

public slots:

    void process();
};
```

Create the worker:

```cpp
Worker* worker = new Worker;

QThread* thread = new QThread;

worker->moveToThread(thread);

thread->start();
```

Then invoke:

```cpp
emit startProcessing();
```

instead of

```cpp
worker->process();
```

This allows Qt to queue the work correctly.

---

# Signals & Slots Across Threads

Qt automatically handles communication between threads.

Example:

```

GUI Thread

↓

emit signal()

↓

Qt detects

↓

Receiver lives in Worker Thread

↓

Queue Event

↓

Worker Thread Event Loop

↓

Slot Executes

```

No mutex is required for the signal itself.

---

# Connection Types

Qt supports several connection types.

## AutoConnection (Default)

Qt chooses automatically.

Same thread

↓

DirectConnection

Different threads

↓

QueuedConnection

---

## DirectConnection

```

Signal

↓

Slot executes immediately

```

Runs in the sender's thread.

---

## QueuedConnection 

```

Signal

↓

Queue Event

↓

Receiver Event Loop

↓

Slot Executes

```

Runs in the receiver's thread.

This is the safest option for thread communication.

---

## BlockingQueuedConnection

Sender waits until receiver finishes.

Useful occasionally.

Can deadlock if used incorrectly.

---

## UniqueConnection

Avoids duplicate connections.

---

# Updating QML from Threads

QML objects live in the GUI thread.

Never do this:

```cpp
workerThread:

myRectangle->setWidth(500);
```

Undefined behavior.

Instead:

```

Worker

↓

Signal

↓

GUI Thread

↓

QML Updates

```

Example:

```cpp
emit progressChanged(80);
```

Connected to:

```cpp
Backend::setProgress()
```

QML automatically updates.

---

# moveToThread()

Moves a QObject to another thread.

```cpp
worker->moveToThread(thread);
```

What changes?

- queued signals
- timers
- events
- deleteLater()

What does NOT change?

Direct C++ calls.

---

## Rules

QObject cannot be moved if it has a parent.

Bad:

```cpp
QObject parent;

Worker worker(&parent);

worker.moveToThread(thread);
```

Qt will refuse.

---

# Common Mistakes

## 1. Subclassing QThread for work

Wrong:

```cpp
class WorkerThread : public QThread
{
};
```

Better:

```

QObject Worker

+

QThread

```

---

## 2. Updating GUI from Worker Thread

Wrong.

Only GUI thread may access UI.

---

## 3. Long operations inside GUI thread

Wrong.

Move heavy work to worker thread.

---

## 4. Calling methods directly

Wrong:

```cpp
worker->process();
```

Correct:

```cpp
emit startProcessing();
```

---

## 5. Forgetting Event Loop

Queued signals require an active event loop.

Without it:

- timers fail
- queued slots never execute

---

# Complete Example

```cpp
Worker* worker = new Worker;

QThread* thread = new QThread;

worker->moveToThread(thread);

QObject::connect(thread,
                 &QThread::finished,
                 worker,
                 &QObject::deleteLater);

QObject::connect(this,
                 &Controller::startWork,
                 worker,
                 &Worker::process);

QObject::connect(worker,
                 &Worker::finished,
                 thread,
                 &QThread::quit);

thread->start();

emit startWork();
```

Flow:

```

GUI Thread

↓

emit startWork()

↓

Queued Signal

↓

Worker Thread

↓

process()

↓

finished()

↓

thread quits

↓

worker deleted

```

---

# Best Practices

✅ Keep GUI work inside the GUI thread.

✅ Use Worker Objects.

✅ Communicate using signals and slots.

✅ Prefer QueuedConnection across threads.

✅ Never access QML objects directly from worker threads.

✅ Avoid shared mutable data whenever possible.

✅ Use moveToThread() instead of subclassing QThread for business logic.

✅ Let Qt manage cross-thread communication through its event system.

---

#  Questions

## What is thread affinity?

The thread that owns a QObject and whose event loop delivers queued signals, events, timers, and deferred calls to that object.

---

## Does moveToThread() move code execution?

No.

It changes the object's thread affinity, not where direct function calls execute.

---

## Can QML objects live in worker threads?

Generally, no.

Visual QML objects (`QQuickItem`, `Window`, etc.) must remain in the GUI thread.

---

## Why should GUI updates happen only in the main thread?

The Qt GUI framework is not thread-safe.

Accessing GUI objects from multiple threads can cause race conditions and crashes.

---

## Why use signals instead of mutexes?

Signals and slots provide a safe, asynchronous communication mechanism between threads. Mutexes are still needed when multiple threads access the same shared data.

---

## What does QueuedConnection do?

It posts the slot invocation as an event to the receiver's event loop, ensuring the slot executes in the receiver's thread.

---

## What's the difference between QThread and a Worker?

- **QThread** manages an operating system thread and its event loop.
- **Worker (`QObject`)** contains the application's business logic and is moved to the thread using `moveToThread()`.

---

## Why is the Worker Object pattern recommended?

It separates **thread management** (`QThread`) from **application logic** (`QObject`), leading to cleaner, safer, and more maintainable code.

---

# Summary

Qt's threading model revolves around **QObject thread affinity** and the **event loop**.

The recommended architecture is:

```
GUI Thread
    │
    │  Signal
    ▼
Worker (QObject)
    │
moveToThread()
    ▼
QThread
    │
Operating System Thread
```

Remember these key principles:

- **QThread manages a thread; it should not contain your business logic.**
- **QObject performs the work and has a thread affinity.**
- **Queued signals execute in the receiver's thread.**
- **Only the GUI thread may update QML or Qt Widgets.**
- **The Worker Object pattern with `moveToThread()` is the modern, recommended approach for Qt multithreading.**

#pragma once
#include <QObject>
#include <QThread>
#include <QtGlobal>

#include <stop_token>
#include <typeinfo>

namespace client
{
template <typename T> class Threaded final : public QObject
{
  public:
    Threaded(const Threaded &other) = delete;
    Threaded &operator=(const Threaded &other) = delete;
    Threaded(Threaded &&other) noexcept = default;
    Threaded &operator=(Threaded &&other) noexcept = default;

    template <typename... Args>
    explicit Threaded(Args &&...objectArgs) : QObject(nullptr), m_thread(new QThread(this)), m_object(new T(std::forward<Args>(objectArgs)...))
    {
        m_object->moveToThread(m_thread);
        connect(m_thread, &QThread::finished, m_object, &T::deleteLater);
    }

    explicit Threaded(T *object) : QObject(nullptr), m_thread(new QThread(this)), m_object(object)
    {
        m_object->setParent(nullptr);
        m_object->moveToThread(m_thread);
        connect(m_thread, &QThread::finished, m_object, &T::deleteLater);
    }

    ~Threaded() override
    {
        constexpr int waitTimeoutMs = 5000;
        const char *typeName = typeid(T).name();
        qInfo("[SHUTDOWN] Threaded<%s>: quit (running=%d)", typeName, m_thread && m_thread->isRunning());
        if (!m_thread)
            return;

        m_stopSource.request_stop();
        m_thread->quit();
        if (m_stopSource.stop_possible())
            m_thread->wait();
        else if (!m_thread->wait(waitTimeoutMs))
        {
            qWarning("[SHUTDOWN] Threaded<%s>: wait timed out after %d ms, terminating", typeName, waitTimeoutMs);
            m_thread->terminate();
            m_thread->wait(1000);
        }
        qInfo("[SHUTDOWN] Threaded<%s>: finished", typeName);
    }

    template <typename Func, typename... Args> void onStarted(Func slot, Args &&...args)
    {
        if constexpr (sizeof...(Args) == 0)
        {
            connect(m_thread, &QThread::started, m_object, slot);
        }
        else
        {
            connect(m_thread, &QThread::started, m_object, [this, slot, ... args = std::forward<Args>(args)] { (m_object->*slot)(args...); });
        }
    }

    template <typename Func, typename... Args> void onFinished(Func slot, Args &&...args)
    {
        if constexpr (sizeof...(Args) == 0)
        {
            connect(m_thread, &QThread::finished, m_object, slot);
        }
        else
        {
            connect(m_thread, &QThread::finished, m_object, [this, slot, ... args = std::forward<Args>(args)] { (m_object->*slot)(args...); });
        }
    }

    template <typename Signal, typename Slot> void on(Signal signal, Slot slot)
    {
        connect(m_thread, signal, m_object, slot);
    }

    T *object() const
    {
        return m_object;
    }

    QThread *objectThread() const
    {
        return m_thread;
    }

    [[nodiscard]] std::stop_token cooperativeStopToken()
    {
        if (!m_stopSource.stop_possible())
            m_stopSource = std::stop_source{};
        return m_stopSource.get_token();
    }

    void start() const
    {
        m_thread->start();
    }

  private:
    QThread *m_thread{nullptr};
    T *m_object{nullptr};
    std::stop_source m_stopSource{std::nostopstate};
};

template <typename T, typename... Args> Threaded<T> make_threaded(Args &&...objectArgs)
{
    return Threaded<T>{std::forward<Args>(objectArgs)...};
}
} // namespace client

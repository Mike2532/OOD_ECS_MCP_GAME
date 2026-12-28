#ifndef OOD_ECS_COMMAND_H
#define OOD_ECS_COMMAND_H
#include <functional>
#include <mutex>
#include <optional>
#include <queue>
#include <utility>

class CommandQueue
{
public:
    using Command = std::function<void()>;

    bool Push(Command command) {
        std::lock_guard lock(m_mutex);
        if (m_closed) {
            return false;
        }
        m_commands.push(std::move(command));
        return true;
    }

    std::optional<Command> Get() {
        std::lock_guard lock(m_mutex);
        if (m_commands.empty()) {
            return std::nullopt;
        }
        Command command = std::move(m_commands.front());
        m_commands.pop();
        return command;
    }

    void Close() {
        std::queue<Command> pending;
        {
            std::lock_guard lock(m_mutex);
            m_closed = true;
            pending.swap(m_commands);
        }
    }
private:
    std::mutex m_mutex;
    std::queue<Command> m_commands;
    bool m_closed = false;
};

#endif //OOD_ECS_COMMAND_H

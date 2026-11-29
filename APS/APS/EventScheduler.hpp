#pragma once

#include <memory>
#include <queue>
#include <vector>

#include "Event.hpp"
#include "Logger/LogSystem.hpp"

struct EventComparator {
    bool operator()(const std::unique_ptr<Event>& a, const std::unique_ptr<Event>& b) const {
        if (a->getTime() != b->getTime()) {
            return a->getTime() > b->getTime();
        }
        return static_cast<int>(a->getType()) > static_cast<int>(b->getType());
    }
};

class EventScheduler {
public:
    explicit EventScheduler(Logger& logger)
        : logger_(logger) {
    }

    void schedule(std::unique_ptr<Event> event) {
        if (!event) {
            return;
        }


        eventQueue_.push(std::move(event));
    }

    void clear() {
        std::priority_queue<
            std::unique_ptr<Event>,
            std::vector<std::unique_ptr<Event>>,
            EventComparator
        > empty;
        std::swap(eventQueue_, empty);
    }

    std::unique_ptr<Event> getNextEvent() {
        if (isEmpty()) {
            return nullptr;
        }

        auto& topRef = const_cast<std::unique_ptr<Event>&>(eventQueue_.top());
        std::unique_ptr<Event> nextEvent = std::move(topRef);

        eventQueue_.pop();

        return nextEvent;
    }

    bool isEmpty() const noexcept {
        return eventQueue_.empty();
    }

    size_t size() const noexcept {
        return eventQueue_.size();
    }

private:
    std::priority_queue<
        std::unique_ptr<Event>,
        std::vector<std::unique_ptr<Event>>,
        EventComparator
    > eventQueue_;

    Logger& logger_;
};
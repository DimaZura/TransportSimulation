//
// Created by mac on 09.11.2026.
//

#ifndef SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_MINHEAP_H
#define SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_MINHEAP_H
#include <memory>
#include <vector>

class BaseAgent;

struct MinHeap {
public:
    void push(const std::shared_ptr<BaseAgent>& agent);
    std::shared_ptr<BaseAgent> getTop() const;
    void pop();
    bool empty() const { return heap.empty(); }
    size_t size() const { return heap.size(); }

private:
    std::vector<std::shared_ptr<BaseAgent>> heap;

    void shiftUp(size_t index);
    // метод просеивания вниз
    void shiftDown(size_t index);
};

#endif //SIMULATION_OF_THE_URBAN_TRANSPORT_SYSTEM_MINHEAP_H

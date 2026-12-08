//
// Created by mac on 09.11.2026.
//

#include "MinHeap.h"

#include "Data/Agent/Agent.h"

void MinHeap::push(const std::shared_ptr<BaseAgent>& agent) {
    heap.push_back(agent);
    this->shiftUp(heap.size() - 1);
}

std::shared_ptr<BaseAgent> MinHeap::getTop() const {
    if (heap.empty()) return nullptr; // Защита от пустого вектора
    return heap[0];
}

void MinHeap::pop() {
    if (heap.empty()) return;

    // Переносим последний элемент на место корня и удаляем его с конца
    heap[0] = heap.back();
    heap.pop_back();

    // Просеиваем новый корень вниз, чтобы восстановить свойства кучи
    if (!heap.empty()) {
        this->shiftDown(0);
    }
}

void MinHeap::shiftUp(size_t index) {
    while (index > 0) {
        size_t parent = (index - 1) / 2;

        if (heap[index]->getWaitFor() < heap[parent]->getWaitFor()) {
            std::swap(heap[index], heap[parent]);
            index = parent;
        } else {
            break;
        }
    }
}

void MinHeap::shiftDown(size_t index) {
    size_t size = heap.size();

    while (2 * index + 1 < size) {
        size_t leftChild = 2 * index + 1;
        size_t rightChild = 2 * index + 2;
        size_t smallest = leftChild;

        // Ищем, какой из потомков меньше
        if (rightChild < size && heap[rightChild]->getWaitFor() < heap[leftChild]->getWaitFor()) {
            smallest = rightChild;
        }

        // Если текущий элемент меньше обоих потомков, куча в порядке
        if (heap[index]->getWaitFor() <= heap[smallest]->getWaitFor()) {
            break;
        }

        std::swap(heap[index], heap[smallest]);
        index = smallest;
    }
}
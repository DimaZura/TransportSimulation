/**
 * ResultModel.js
 * Модель результатов симуляции: хранит загруженность остановок по регионам
 * и управляет текущим моментом времени на шкале симуляции.
 */
export class ResultModel {
  constructor() {
    /** @type {Map<number, Array<{ time: number, workload: number }>>} */
    this.entriesByRegion = new Map();
    /** @type {number[]} */
    this.timeline = [];
    this.currentTime = 0;
    this.maxWorkload = 1;
    this.listeners = new Set();

    /** @type {Map<number, Map<number, number>>} regionId -> (time -> workload) */
    this.workloadByRegionAndTime = new Map();
  }

  subscribe(listener) {
    this.listeners.add(listener);
    return () => this.listeners.delete(listener);
  }

  notify() {
    for (const listener of [...this.listeners]) {
      listener(this);
    }
  }

  get hasData() {
    return this.timeline.length > 0;
  }

  /**
   * Загружает данные, полученные из bridge.readResult().
   */
  setResultData(outputData) {
    this.workloadByRegionAndTime.clear();
    const timeSet = new Set();
    let maxLoad = 1;

    const stops = outputData?.stops ?? [];
    for (const regionBlock of stops) {
      const timeMap = new Map();
      for (const item of regionBlock.entries ?? []) {
        timeMap.set(Number(item.time), Number(item.workload));
        timeSet.add(Number(item.time));
        if (item.workload > maxLoad) {
          maxLoad = item.workload;
        }
      }
      this.workloadByRegionAndTime.set(Number(regionBlock.regionId), timeMap);
    }

    this.timeline = Array.from(timeSet).sort((a, b) => a - b);
    this.maxWorkload = maxLoad;
    this.currentTime = 0;

    this.notify();
  }

  setCurrentTime(time) {
    const numericTime = Number(time);
    if (this.currentTime === numericTime) return;
    this.currentTime = numericTime;
    this.notify();
  }

  

  /**
   * Возвращает нагрузку ровно в указанную минуту time (если записи нет — возвращает 0).
   */
  getWorkloadAt(regionId, time = this.currentTime) {
    const timeMap = this.workloadByRegionAndTime.get(Number(regionId));
    if (!timeMap) return 0;

    return timeMap.get(Number(time)) ?? 0;
  }
}

/**
 * ReadResult.ts
 *
 * Чтение и разбор выходного файла результатов работы C++-движка.
 *
 * Формат данных об остановках:
 * region_id:
 *    time: workload
 *    time: workload
 * ...
 */

import { readFile } from "node:fs/promises";

export interface TimeWorkloadEntry {
  /** Момент времени симуляции. */
  time: number;
  /** Загруженность / количество пассажиров (workout). */
  workload: number;
}

export interface RegionStopWorkload {
  /** Идентификатор региона / остановки. */
  regionId: number;
  /** Хронология загруженности по моментам времени. */
  entries: TimeWorkloadEntry[];
}

export interface SimulationOutputData {
  /** Данные о загруженности остановок по регионам. */
  stops: RegionStopWorkload[];
  // Сюда в будущем можно добавить новые поля (например, routes, metrics и т.д.)
}

export class ReadResultError extends Error {
  constructor(message: string) {
    super(message);
    this.name = "ReadResultError";
  }
}

/**
 * Читает файл результатов с диска и выполняет общий разбор всех секций.
 */
export async function readSimulationResult(
  filePath: string,
): Promise<SimulationOutputData> {
  const source = await readFile(filePath, "utf8");
  return parseSimulationResult(source);
}

/**
 * Общий метод разбора текста результатов симуляции.
 * Координирует вызов специализированных парсеров для различных типов данных.
 */
export function parseSimulationResult(
  source: string,
): SimulationOutputData {
  const lines = source
    .split(/\r?\n/)
    .map((line) => line.replace(/#.*/, "").trimEnd())
    .filter((line) => line.trim().length > 0);

  if (lines.length === 0) {
    throw new ReadResultError("Файл результатов моделирования пуст.");
  }

  // Вызываем специализированный парсер данных об остановках.
  // При появлении новых секций в логе сюда добавятся вызовы других парсеров.
  const stops = parseStopsData(lines);

  return {
    stops,
  };
}

/**
 * Парсер данных о загруженности остановок.
 * Ожидает блоки вида:
 *   <region_id>:
 *      <time>: <workload>
 */
export function parseStopsData(
  lines: string[],
): RegionStopWorkload[] {
  const result: RegionStopWorkload[] = [];
  const seenRegionIds = new Set<number>();
  let currentRegion: RegionStopWorkload | null = null;

  for (let i = 0; i < lines.length; i++) {
    const rawLine = lines[i];
    const trimmed = rawLine.trim();
    const lineNumber = i + 1;

    // 1. Заголовок блока региона: "0:" или "5:"
    const regionMatch = /^(\d+):$/.exec(trimmed);
    if (regionMatch) {
      const regionId = parseSafeNonNegativeInt(
        regionMatch[1],
        `ID региона в строке ${lineNumber}`,
      );

      if (seenRegionIds.has(regionId)) {
        throw new ReadResultError(
          `Повторяющийся блок региона ${regionId} в строке ${lineNumber}.`,
        );
      }

      seenRegionIds.add(regionId);
      currentRegion = {
        regionId,
        entries: [],
      };
      result.push(currentRegion);
      continue;
    }

    // 2. Запись внутри блока региона: "446: 5"
    const entryMatch = /^(\d+):\s*(\d+)$/.exec(trimmed);
    if (entryMatch) {
      if (!currentRegion) {
        throw new ReadResultError(
          `Обнаружена запись "${trimmed}" (строка ${lineNumber}) до объявления region_id.`,
        );
      }

      const time = parseSafeNonNegativeInt(
        entryMatch[1],
        `время в строке ${lineNumber} (регион ${currentRegion.regionId})`,
      );
      const workload = parseSafeNonNegativeInt(
        entryMatch[2],
        `загруженность в строке ${lineNumber} (регион ${currentRegion.regionId})`,
      );

      currentRegion.entries.push({ time, workload });
      continue;
    }

    // 3. Неизвестный формат строки
    throw new ReadResultError(
      `Некорректный формат данных в строке ${lineNumber}: "${trimmed}".`,
    );
  }

  return result;
}

/**
 * Вспомогательная проверка целого неотрицательного числа.
 */
function parseSafeNonNegativeInt(
  raw: string,
  description: string,
): number {
  const value = Number(raw);

  if (!Number.isSafeInteger(value) || value < 0) {
    throw new ReadResultError(
      `Некорректное числовое значение для «${description}»: "${raw}".`,
    );
  }

  return value;
}

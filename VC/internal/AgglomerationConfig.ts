/**
 * AgglomerationConfig.ts
 *
 * Парсер файла конфигурации карты агломерации.
 * Разделители — пробелы и переводы строк.
 *
 * Формат:
 * 3 3               // width height
 * 0                 // region id
 * 10 5 0            // Residential Working Educational
 * 1
 * 20 5 0
 * ...
 *
 * Комментарии после # игнорируются.
 */

import { readFile } from "node:fs/promises";

export enum RegionType {
  Residential = 0,
  Working = 1,
  Educational = 2,
}

export interface RegionPlaces {
  [RegionType.Residential]: number;
  [RegionType.Working]: number;
  [RegionType.Educational]: number;
}

export interface RegionConfig {
  id: number;
  places: RegionPlaces;
}

export interface AgglomerationConfig {
  width: number;
  height: number;
  regions: RegionConfig[];
}

export class AgglomerationConfigError extends Error {
  constructor(message: string) {
    super(message);
    this.name = "AgglomerationConfigError";
  }
}

/** Читает файл с диска и разбирает его. */
export async function readAgglomerationConfig(
  filePath: string,
): Promise<AgglomerationConfig> {
  const contents = await readFile(filePath, "utf8");
  return parseAgglomerationConfig(contents);
}

/**
 * Разбирает текст конфигурации.
 * Порядок регионов сохраняется; id не обязан совпадать с индексом массива.
 */
export function parseAgglomerationConfig(
  source: string,
): AgglomerationConfig {
  const tokens = source
    .split(/\r?\n/)
    .map((line) => line.replace(/#.*/, "").trim())
    .filter((line) => line.length > 0)
    .flatMap((line) => line.split(/\s+/));

  if (tokens.length === 0) {
    throw new AgglomerationConfigError("Файл конфигурации пуст.");
  }

  let cursor = 0;

  const readInteger = (description: string): number => {
    const token = tokens[cursor];

    if (token === undefined) {
      throw new AgglomerationConfigError(
        `Файл неожиданно закончился при чтении: ${description}.`,
      );
    }

    cursor += 1;
    const value = Number(token);

    if (!Number.isSafeInteger(value)) {
      throw new AgglomerationConfigError(
        `Ожидалось целое число для «${description}», получено: "${token}".`,
      );
    }

    return value;
  };

  const width = readInteger("ширина сетки");
  const height = readInteger("высота сетки");

  if (width <= 0 || height <= 0) {
    throw new AgglomerationConfigError(
      `Размеры сетки должны быть положительными: ${width} × ${height}.`,
    );
  }

  const regionCount = width * height;
  if (!Number.isSafeInteger(regionCount)) {
    throw new AgglomerationConfigError("Размер сетки слишком велик.");
  }

  const regions: RegionConfig[] = [];
  const seenIds = new Set<number>();

  for (let i = 0; i < regionCount; i += 1) {
    const id = readInteger(`id региона №${i + 1}`);

    if (id < 0) {
      throw new AgglomerationConfigError(
        `Индекс региона не может быть отрицательным: ${id}.`,
      );
    }

    if (seenIds.has(id)) {
      throw new AgglomerationConfigError(
        `Обнаружен повторяющийся id региона: ${id}.`,
      );
    }
    seenIds.add(id);

    const residential = readInteger(`Residential региона ${id}`);
    const working = readInteger(`Working региона ${id}`);
    const educational = readInteger(`Educational региона ${id}`);

    if (residential < 0 || working < 0 || educational < 0) {
      throw new AgglomerationConfigError(
        `Количество мест в регионе ${id} не может быть отрицательным.`,
      );
    }

    regions.push({
      id,
      places: {
        [RegionType.Residential]: residential,
        [RegionType.Working]: working,
        [RegionType.Educational]: educational,
      },
    });
  }

  if (cursor < tokens.length) {
    throw new AgglomerationConfigError(
      `После чтения ${regionCount} регионов остались лишние данные: "${tokens[cursor]}".`,
    );
  }

  return { width, height, regions };
}

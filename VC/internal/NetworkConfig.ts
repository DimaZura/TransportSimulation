/**
 * NetworkConfig.ts
 *
 * Чтение, разбор и сохранение конфигурации транспортной сети.
 *
 * Формат файла:
 *
 * n                   // количество узлов
 * id                  // ID узла
 * x y                 // координаты
 * road train metro bus walk
 * ...                 // повторить n раз
 *
 * n                   // количество линий
 * id                  // ID линии
 * type                // тип транспорта
 * m                   // количество остановок
 * q w ...             // ID узлов в направленном порядке
 * ...                 // повторить n раз
 */

import { readFile, writeFile, rename, unlink } from "node:fs/promises";

export enum TransportType {
  Road = 0,
  Train = 1,
  Metro = 2,
  Bus = 3,
  Walk = 4,
}

export interface TransportNode {
  id: number;
  x: number;
  y: number;
  capacity: Record<TransportType, number>;
}

export interface TransportLine {
  id: number;
  type: TransportType;
  /** Направленный порядок ID узлов/остановок. */
  stops: number[];
}

export interface NetworkConfig {
  nodes: TransportNode[];
  lines: TransportLine[];
}

export class NetworkConfigError extends Error {
  constructor(message: string) {
    super(message);
    this.name = "NetworkConfigError";
  }
}

const TRANSPORT_TYPES = [
  TransportType.Road,
  TransportType.Train,
  TransportType.Metro,
  TransportType.Bus,
  TransportType.Walk,
] as const;

/**
 * Читает конфигурацию из файла.
 */
export async function readNetworkConfig(
  filePath: string,
): Promise<NetworkConfig> {
  const source = await readFile(filePath, "utf8");
  return parseNetworkConfig(source);
}

/**
 * Разбирает конфигурацию из строки.
 */
export function parseNetworkConfig(
  source: string,
): NetworkConfig {
  const tokens = source
    .split(/\r?\n/)
    .map((line) => line.replace(/#.*/, "").trim())
    .filter((line) => line.length > 0)
    .flatMap((line) => line.split(/\s+/));

  let cursor = 0;

  const readInt = (description: string): number => {
    const token = tokens[cursor];

    if (token === undefined) {
      throw new NetworkConfigError(
        `Файл неожиданно закончился при чтении: ${description}.`,
      );
    }

    cursor++;

    if (!/^-?\d+$/.test(token)) {
      throw new NetworkConfigError(
        `Ожидалось целое число для «${description}», ` +
        `получено "${token}".`,
      );
    }

    const value = Number(token);

    if (!Number.isSafeInteger(value)) {
      throw new NetworkConfigError(
        `Число для «${description}» выходит за безопасный диапазон.`,
      );
    }

    return value;
  };

  const readNonNegativeInt = (description: string): number => {
    const value = readInt(description);

    if (value < 0) {
      throw new NetworkConfigError(
        `Значение «${description}» не может быть отрицательным.`,
      );
    }

    return value;
  };

  const readCount = (description: string): number => {
    const count = readNonNegativeInt(description);

    if (count > 1_000_000) {
      throw new NetworkConfigError(
        `Слишком большое значение «${description}»: ${count}.`,
      );
    }

    return count;
  };

  const readTransportValues = (
    description: string,
  ): Record<TransportType, number> => {
    const values = {} as Record<TransportType, number>;

    for (const type of TRANSPORT_TYPES) {
      values[type] = readNonNegativeInt(
        `${description}, ${TransportType[type]}`,
      );
    }

    return values;
  };

  // 1. Читаем узлы.
  const nodeCount = readCount("количество узлов");
  const nodes: TransportNode[] = [];
  const nodeIds = new Set<number>();

  for (let i = 0; i < nodeCount; i++) {
    const id = readNonNegativeInt(`ID узла №${i + 1}`);

    if (nodeIds.has(id)) {
      throw new NetworkConfigError(
        `Повторяющийся ID узла: ${id}.`,
      );
    }

    nodeIds.add(id);

    const x = readInt(`координата X узла ${id}`);
    const y = readInt(`координата Y узла ${id}`);

    const capacity = readTransportValues(
      `пропускная способность узла ${id}`,
    );

    nodes.push({ id, x, y, capacity });
  }

  // 2. Читаем линии.
  const lineCount = readCount("количество линий");
  const lines: TransportLine[] = [];
  const lineIds = new Set<number>();

  for (let i = 0; i < lineCount; i++) {
    const id = readNonNegativeInt(`ID линии №${i + 1}`);

    if (lineIds.has(id)) {
      throw new NetworkConfigError(
        `Повторяющийся ID линии: ${id}.`,
      );
    }

    lineIds.add(id);

    const typeValue = readNonNegativeInt(`тип линии ${id}`);

    if (!TRANSPORT_TYPES.includes(typeValue as TransportType)) {
      throw new NetworkConfigError(
        `Неизвестный тип линии ${typeValue}. Допустимы значения 0–4.`,
      );
    }

    const stopCount = readCount(
      `количество остановок линии ${id}`,
    );

    if (stopCount === 0) {
      throw new NetworkConfigError(
        `У линии ${id} должна быть хотя бы одна остановка.`,
      );
    }

    const stops: number[] = [];

    for (let j = 0; j < stopCount; j++) {
      stops.push(
        readNonNegativeInt(
          `остановка №${j + 1} линии ${id}`,
        ),
      );
    }

    lines.push({
      id,
      type: typeValue as TransportType,
      stops,
    });
  }

  // После линий больше не должно быть данных.
  if (cursor < tokens.length) {
    throw new NetworkConfigError(
      `После чтения конфигурации остались лишние данные: ` +
      `"${tokens[cursor]}".`,
    );
  }

  // Проверяем ссылки линий на узлы.
  for (const line of lines) {
    for (const stopId of line.stops) {
      if (!nodeIds.has(stopId)) {
        throw new NetworkConfigError(
          `Линия ${line.id} ссылается на отсутствующий узел ${stopId}.`,
        );
      }
    }
  }

  return {
    nodes,
    lines,
  };
}

/**
 * Сериализует модель сети в формат конфигурационного файла.
 */
export function serializeNetworkConfig(
  config: NetworkConfig,
): string {
  const { nodes, lines } = config;

  if (!Array.isArray(nodes) || !Array.isArray(lines)) {
    throw new NetworkConfigError(
      "Некорректная структура конфигурации сети.",
    );
  }

  // Используем тот же парсер для проверки итоговых данных.
  // Это позволяет проверить уникальность ID и ссылки линий на узлы.
  const content = [
    String(nodes.length),

    ...nodes.flatMap((node) => {
      const capacity = node.capacity;

      return [
        String(node.id),
        `${node.x} ${node.y}`,
        TRANSPORT_TYPES
          .map((type) => capacity?.[type])
          .map((value) => {
            if (
              !Number.isSafeInteger(value) ||
              value < 0
            ) {
              throw new NetworkConfigError(
                "Некорректная пропускная способность узла.",
              );
            }

            return value;
          })
          .join(" "),
      ];
    }),

    String(lines.length),

    ...lines.flatMap((line) => [
      String(line.id),
      String(line.type),
      String(line.stops.length),
      line.stops.join(" "),
    ]),
  ].join("\n") + "\n";

  // Проверяем, что сформированный файл можно разобрать.
  parseNetworkConfig(content);

  return content;
}

/**
 * Сохраняет всю сеть в файл.
 *
 * Запись выполняется через временный файл, чтобы снизить
 * риск повреждения конфигурации при прерывании записи.
 */
export async function saveNetworkConfig(
  filePath: string,
  config: NetworkConfig,
): Promise<void> {
  const content = serializeNetworkConfig(config);
  const tempPath = `${filePath}.tmp`;

  try {
    await writeFile(tempPath, content, "utf8");
    await rename(tempPath, filePath);
  } catch (error) {
    await unlink(tempPath).catch(() => {});
    throw error;
  }
}

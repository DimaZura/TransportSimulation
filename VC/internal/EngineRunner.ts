/**
 * EngineRunner.ts
 *
 * Модуль для запуска внешнего C++-движка симуляции в отдельном процессе
 * и ожидания его завершения.
 */

import { spawn } from "node:child_process";
import { access, constants } from "node:fs/promises";

export interface EngineRunOptions {
  /** Путь к исполняемому файлу C++-движка (например, "./bin/engine" или "engine.exe"). */
  executablePath: string;
  /** Аргументы командной строки (пути к конфигам, выходным файлам, флаги). */
  args: string[];
  /** Рабочая директория процесса (опционально). */
  cwd?: string;
  /** Максимальное время ожидания в миллисекундах (опционально). */
  timeoutMs?: number;
  /** Колбэк для чтения стандартного вывода в реальном времени (опционально). */
  onStdout?: (chunk: string) => void;
  /** Колбэк для чтения потока ошибок в реальном времени (опционально). */
  onStderr?: (chunk: string) => void;
}

export interface EngineRunResult {
  /** Код завершения процесса (0 — успешное выполнение). */
  exitCode: number;
  /** Полный текст стандартного вывода (stdout). */
  stdout: string;
  /** Полный текст потока ошибок (stderr). */
  stderr: string;
  /** Длительность выполнения в миллисекундах. */
  durationMs: number;
}

export class EngineRunnerError extends Error {
  constructor(
    message: string,
    public readonly exitCode?: number | null,
    public readonly stderr?: string,
  ) {
    super(message);
    this.name = "EngineRunnerError";
  }
}

/**
 * Запускает C++-движок в дочернем процессе и ожидает его завершения.
 */
export async function runCppEngine(
  options: EngineRunOptions,
): Promise<EngineRunResult> {
  const {
    executablePath,
    args,
    cwd,
    timeoutMs,
    onStdout,
    onStderr,
  } = options;

  // Проверяем, существует ли бинарный файл и доступен ли он для запуска.
  try {
    await access(executablePath, constants.F_OK | constants.X_OK);
  } catch {
    throw new EngineRunnerError(
      `Исполняемый файл движка не найден или не имеет прав на запуск: "${executablePath}".`,
    );
  }

  return new Promise<EngineRunResult>((resolve, reject) => {
    const startTime = performance.now();
    let stdout = "";
    let stderr = "";
    let isTimedOut = false;

    const child = spawn(executablePath, args, {
      cwd,
      stdio: ["ignore", "pipe", "pipe"],
      windowsHide: true,
    });

    let timer: NodeJS.Timeout | undefined;
    if (timeoutMs !== undefined && timeoutMs > 0) {
      timer = setTimeout(() => {
        isTimedOut = true;
        child.kill("SIGKILL");
      }, timeoutMs);
    }

    child.stdout.setEncoding("utf8");
    child.stdout.on("data", (chunk: string) => {
      stdout += chunk;
      onStdout?.(chunk);
    });

    child.stderr.setEncoding("utf8");
    child.stderr.on("data", (chunk: string) => {
      stderr += chunk;
      onStderr?.(chunk);
    });

    // Ошибка самого запуска (например, неверная архитектура бинарника).
    child.on("error", (err) => {
      if (timer) clearTimeout(timer);
      reject(
        new EngineRunnerError(
          `Не удалось запустить процесс движка: ${err.message}`,
        ),
      );
    });

    // Процесс завершился.
    child.on("close", (code, signal) => {
      if (timer) clearTimeout(timer);
      const durationMs = Math.round(performance.now() - startTime);

      if (isTimedOut) {
        reject(
          new EngineRunnerError(
            `Превышено время ожидания движка (${timeoutMs} мс). Процесс принудительно остановлен.`,
            code,
            stderr,
          ),
        );
        return;
      }

      if (signal) {
        reject(
          new EngineRunnerError(
            `Процесс движка был прерван сигналом: ${signal}.`,
            code,
            stderr,
          ),
        );
        return;
      }

      const exitCode = code ?? -1;

      if (exitCode !== 0) {
        reject(
          new EngineRunnerError(
            `Движок завершился с ошибкой (код ${exitCode}).`,
            exitCode,
            stderr,
          ),
        );
        return;
      }

      resolve({
        exitCode,
        stdout,
        stderr,
        durationMs,
      });
    });
  });
}

/**
 * View/scripts/build-all.mjs
 *
 * Единый скрипт полной сборки проекта:
 *  1. Сборка C++-движка (CMake Release) и копирование бинарника в View/resources/bin
 *  2. Компиляция TypeScript-модуля VC (npm run build) и обновление локальной зависимости
 *  3. Упаковка финального приложения через electron-builder
 */

import { execSync } from 'node:child_process';
import { copyFileSync, mkdirSync, chmodSync, existsSync } from 'node:fs';
import { dirname, resolve, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const __filename = fileURLToPath(import.meta.url);
const __dirname = dirname(__filename);

// Корень папки View (поднимаемся на один уровень из View/scripts)
const viewDir = resolve(__dirname, '..');
// Корень всего репозитория (поднимаемся на два уровня из View/scripts)
const rootDir = resolve(__dirname, '../..');

const cppProjectDir = resolve(rootDir, 'Simulation_of_the_urban_transport_system');
const cppBuildDir = resolve(cppProjectDir, 'build-release');
const vcDir = resolve(rootDir, 'VC');
const resourcesBinDir = resolve(viewDir, 'resources', 'bin');

const isWin = process.platform === 'win32';
const binName = isWin
  ? 'Simulation_of_the_urban_transport_system.exe'
  : 'Simulation_of_the_urban_transport_system';

function runStep(title, command, cwd) {
  console.log(`\n========================================`);
  console.log(`▶ ${title}`);
  console.log(`========================================`);
  execSync(command, { cwd, stdio: 'inherit' });
}

try {
  // 1. Сборка C++-движка в режиме Release
  runStep(
    'Шаг 1/3: Сборка C++-движка (CMake Release)',
    `cmake -B "${cppBuildDir}" -S "${cppProjectDir}" -DCMAKE_BUILD_TYPE=Release && cmake --build "${cppBuildDir}" --config Release`,
    cppProjectDir,
  );

  // Копируем собранный бинарник в View/resources/bin
  const builtBinaryPath = isWin
    ? join(cppBuildDir, 'Release', binName)
    : join(cppBuildDir, binName);

  const fallbackBinaryPath = join(cppBuildDir, binName);
  const sourceBinary = existsSync(builtBinaryPath) ? builtBinaryPath : fallbackBinaryPath;

  if (!existsSync(sourceBinary)) {
    throw new Error(`Скомпилированный бинарник не найден по пути: ${sourceBinary}`);
  }

  mkdirSync(resourcesBinDir, { recursive: true });
  const targetBinary = join(resourcesBinDir, binName);
  copyFileSync(sourceBinary, targetBinary);

  if (!isWin) {
    chmodSync(targetBinary, 0o755);
  }
  console.log(`✔ Бинарник скопирован в: ${targetBinary}`);

  // 2. Компиляция TypeScript-модуля VC и обновление пакета в View
  runStep('Шаг 2/3: Компиляция модуля VC (TypeScript)', 'npm run build', vcDir);
  runStep('Обновление локальной зависимости vc-module в View', `npm install "${vcDir}"`, viewDir);

  // 3. Общая сборка Electron-приложения
  runStep('Шаг 3/3: Упаковка приложения (electron-builder)', 'npm run dist', viewDir);

  console.log(`\n✅ Сборка успешно завершена! Готовый установщик находится в: ${resolve(viewDir, 'release')}`);
} catch (error) {
  console.error(`\n❌ Ошибка во время сборки:\n${error.message}`);
  process.exit(1);
}

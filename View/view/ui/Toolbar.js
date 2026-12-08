export class Toolbar {
  /**
   * @param {EditorState} editorState - Модель состояния редактора
   * @param {() => Promise<void>} onOpenDirectory - Колбэк открытия директории
   * @param {() => Promise<void>} onSave - Колбэк сохранения network.txt
   * @param {() => Promise<any>} onRun - Колбэк запуска C++-движка
   */
  constructor(editorState, onOpenDirectory, onSave, onRun) {
    this.state = editorState;
    this.onOpenDirectory = onOpenDirectory;
    this.onSave = onSave;
    this.onRun = onRun;
    this.isRunning = false;

    this.transportTypes = [
      { id: 0, name: "Автодорога" },
      { id: 1, name: "Поезд" },
      { id: 2, name: "Метро" },
      { id: 3, name: "Автобус" },
      { id: 4, name: "Пешеход" },
    ];

    this.container = null;
    this.statusBadge = null;
    this.dirBadge = null;

    this.initDOM();
    this.initEvents();

    this.state.subscribe(() => this.updateActiveButtons());
  }

  initDOM() {
    const style = document.createElement("style");
    style.textContent = `
      .editor-toolbar {
        background-color: #ffffff;
        padding: 10px 20px;
        border-bottom: 1px solid #eaecf0;
        display: flex;
        gap: 14px;
        align-items: center;
        flex-wrap: wrap;
        box-shadow: 0px 2px 4px rgba(0, 0, 0, 0.02);
      }
      .toolbar-group {
        display: flex;
        gap: 6px;
        border-right: 1px solid #d0d5dd;
        padding-right: 14px;
        align-items: center;
      }
      .toolbar-group:last-of-type { border-right: none; }
      .toolbar-btn {
        background-color: #ffffff;
        border: 1px solid #d0d5dd;
        padding: 7px 12px;
        font-size: 13px;
        font-weight: 500;
        color: #344054;
        border-radius: 6px;
        cursor: pointer;
        transition: all 0.2s ease;
        white-space: nowrap;
      }
      .toolbar-btn:hover:not(:disabled) { background-color: #f9fafb; color: #1d2939; }
      .toolbar-btn:disabled { opacity: 0.6; cursor: not-allowed; }
      .toolbar-btn.active { background-color: #2563eb; border-color: #2563eb; color: #ffffff; }
      .toolbar-btn-save { background-color: #ffffff; border-color: #98a2b3; color: #344054; }
      .toolbar-btn-save:hover:not(:disabled) { background-color: #f2f4f7; }
      .toolbar-btn-run { background-color: #16a34a; border-color: #16a34a; color: #ffffff; }
      .toolbar-btn-run:hover:not(:disabled) { background-color: #15803d; border-color: #15803d; }
      .toolbar-select {
        padding: 7px 10px;
        font-size: 13px;
        border: 1px solid #d0d5dd;
        border-radius: 6px;
        background-color: #ffffff;
        color: #344054;
        cursor: pointer;
        outline: none;
      }
      .toolbar-label {
        font-size: 12px;
        font-weight: 600;
        color: #667085;
        text-transform: uppercase;
        letter-spacing: 0.5px;
        margin-right: 4px;
        white-space: nowrap;
      }
      .toolbar-dir-badge {
        font-family: ui-monospace, SFMono-Regular, Menlo, monospace;
        font-size: 12px;
        color: #475467;
        background-color: #f2f4f7;
        padding: 5px 8px;
        border-radius: 6px;
        max-width: 180px;
        overflow: hidden;
        text-overflow: ellipsis;
        white-space: nowrap;
      }
      .toolbar-status { font-size: 13px; color: #475467; margin-left: auto; }
      .toolbar-status.error { color: #d92d20; font-weight: 500; }
      .toolbar-status.success { color: #16a34a; font-weight: 500; }
    `;
    document.head.appendChild(style);

    this.container = document.createElement("div");
    this.container.className = "editor-toolbar";

    this.container.innerHTML = `
      <div class="toolbar-group">
        <button
          class="toolbar-btn"
          data-action="open-dir"
          title="Выбрать папку с файлами agg.txt и network.txt"
        >
          📂 Открыть папку
        </button>
        <span class="toolbar-dir-badge" id="toolbarDirBadge" title="Папка не выбрана">
          Не выбрана
        </span>
      </div>

      <div class="toolbar-group">
        <span class="toolbar-label">Режим:</span>
        <button class="toolbar-btn" data-mode="select">Указатель</button>
        <button class="toolbar-btn" data-mode="create_line">Строить линии</button>
        <button class="toolbar-btn" data-mode="route_edit">Маршруты</button>
      </div>

      <div class="toolbar-group">
        <span class="toolbar-label">Тип:</span>
        <select class="toolbar-select" id="transportTypeSelect">
          ${this.transportTypes
            .map((t) => `<option value="${t.id}">${t.name}</option>`)
            .join("")}
        </select>
      </div>

      <div class="toolbar-group">
        <button
          class="toolbar-btn toolbar-btn-save"
          data-action="save"
          title="Сохранить изменения в network.txt"
        >
          Сохранить
        </button>

        <button
          class="toolbar-btn toolbar-btn-run"
          data-action="run"
          title="Запустить симуляцию"
        >
          ▶ Запустить
        </button>
      </div>

      <span class="toolbar-status" id="toolbarStatus"></span>
    `;

    document.body.insertBefore(this.container, document.body.firstChild);
    this.statusBadge = this.container.querySelector("#toolbarStatus");
    this.dirBadge = this.container.querySelector("#toolbarDirBadge");

    const select = this.container.querySelector("#transportTypeSelect");
    if (select) {
      select.value = String(this.state.selectedTransportType);
    }

    this.updateActiveButtons();
  }

  initEvents() {
    this.container.addEventListener("click", (e) => {
      const target = e.target;
      if (!(target instanceof Element)) return;

      if (target.closest('[data-action="open-dir"]')) {
        this.handleOpenDirectory();
        return;
      }

      const modeButton = target.closest("[data-mode]");
      if (modeButton) {
        const newMode = modeButton.getAttribute("data-mode");
        if (newMode) this.state.setMode(newMode);
        return;
      }

      if (target.closest('[data-action="save"]')) {
        this.handleSave();
        return;
      }

      if (target.closest('[data-action="run"]')) {
        this.handleRun();
      }
    });

    const select = this.container.querySelector("#transportTypeSelect");
    if (select) {
      select.addEventListener("change", (e) => {
        this.state.setTransportType(Number(e.target.value));
      });
    }
  }

  setStatus(text, type = "normal") {
    if (!this.statusBadge) return;
    this.statusBadge.textContent = text;
    this.statusBadge.className = `toolbar-status ${type}`;
  }

  async handleOpenDirectory() {
    if (!this.onOpenDirectory) return;
    try {
      await this.onOpenDirectory();
    } catch (error) {
      console.error("Ошибка при открытии директории:", error);
      this.setStatus("Ошибка загрузки папки", "error");
      alert(`Не удалось загрузить agg.txt и network.txt из выбранной папки:\n${error.message}`);
    }
  }

  async handleSave() {
    if (!this.state.projectDirectory) {
      alert("Сначала выберите папку проекта.");
      return;
    }

    try {
      this.setStatus("Сохранение network.txt...");
      await this.onSave();
      this.state.setDirty(false);
      this.setStatus("network.txt сохранён", "success");
    } catch (error) {
      console.error("Не удалось сохранить network.txt:", error);
      this.setStatus("Ошибка сохранения", "error");
      alert(`Не удалось сохранить network.txt:\n${error.message}`);
    }
  }

  async handleRun() {
    if (this.isRunning || !this.onRun) return;
    if (!this.state.projectDirectory) {
      alert("Сначала выберите папку проекта.");
      return;
    }

    const runBtn = this.container.querySelector('[data-action="run"]');

    try {
      this.isRunning = true;
      if (runBtn) {
        runBtn.disabled = true;
        runBtn.textContent = "⏳ Расчёт...";
      }

      if (this.state.isDirty) {
        this.setStatus("Сохранение network.txt...");
        await this.onSave();
        this.state.setDirty(false);
      }

      this.setStatus("Выполняется симуляция...");
      const result = await this.onRun();

      this.setStatus(`Готово (${result.durationMs} мс)`, "success");
    } catch (error) {
      console.error("Ошибка при запуске симуляции:", error);
      this.setStatus("Ошибка симуляции", "error");
      alert(`Ошибка при выполнении моделирования:\n${error.message}`);
    } finally {
      this.isRunning = false;
      if (runBtn) {
        runBtn.disabled = false;
        runBtn.textContent = "▶ Запустить";
      }
    }
  }

  updateActiveButtons() {
    if (!this.container) return;

    const buttons = this.container.querySelectorAll("[data-mode]");
    buttons.forEach((btn) => {
      const btnMode = btn.getAttribute("data-mode");
      btn.classList.toggle("active", btnMode === this.state.mode);
    });

    const select = this.container.querySelector("#transportTypeSelect");
    if (select && Number(select.value) !== this.state.selectedTransportType) {
      select.value = String(this.state.selectedTransportType);
    }

    const saveBtn = this.container.querySelector('[data-action="save"]');
    if (saveBtn) {
      saveBtn.textContent = this.state.isDirty ? "Сохранить *" : "Сохранить";
    }

    if (this.dirBadge) {
      const dir = this.state.projectDirectory;
      if (dir) {
        const folderName = dir.split(/[/\\]/).filter(Boolean).pop() ?? dir;
        this.dirBadge.textContent = folderName;
        this.dirBadge.title = dir;
      } else {
        this.dirBadge.textContent = "Не выбрана";
        this.dirBadge.title = "Папка не выбрана";
      }
    }
  }
}

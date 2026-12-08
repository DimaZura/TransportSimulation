/**
 * TimelineBar.js
 * Панель управления временем симуляции: слайдер полной шкалы суток (0–1440 мин)
 * и автовоспроизведение.
 */

const DAY_MINUTES = 1440;
const PLAYBACK_STEP_MINUTES = 1; // Шаг времени за один тик анимации
const PLAYBACK_INTERVAL_MS = 150; // Скорость воспроизведения

export class TimelineBar {
  /**
   * @param {ResultModel} resultModel
   */
  constructor(resultModel) {
    this.model = resultModel;
    this.playTimer = null;

    this.container = null;
    this.slider = null;
    this.timeLabel = null;
    this.playBtn = null;

    this.initDOM();
    this.initEvents();
    this.model.subscribe(() => this.syncUI());
  }

  initDOM() {
    const style = document.createElement("style");
    style.textContent = `
      .timeline-bar {
        background-color: #ffffff;
        padding: 8px 20px;
        border-bottom: 1px solid #eaecf0;
        display: flex;
        align-items: center;
        gap: 12px;
      }
      .timeline-bar.hidden {
        display: none;
      }
      .timeline-btn {
        background-color: #f2f4f7;
        border: 1px solid #d0d5dd;
        color: #344054;
        padding: 4px 10px;
        border-radius: 6px;
        font-size: 12px;
        font-weight: 600;
        cursor: pointer;
      }
      .timeline-btn:hover {
        background-color: #e4e7ec;
      }
      .timeline-slider {
        flex: 1;
        cursor: pointer;
      }
      .timeline-value {
        font-family: ui-monospace, SFMono-Regular, Menlo, monospace;
        font-size: 13px;
        font-weight: 600;
        color: #1d2939;
        min-width: 115px;
        text-align: right;
      }
    `;
    document.head.appendChild(style);

    this.container = document.createElement("div");
    this.container.className = "timeline-bar hidden";
    this.container.innerHTML = `
      <button type="button" class="timeline-btn" id="tlPlayBtn">▶ Пуск</button>
      <input type="range" class="timeline-slider" id="tlSlider" min="0" max="${DAY_MINUTES}" value="0" />
      <span class="timeline-value" id="tlValue">00:00 (0)</span>
    `;

    const header = document.querySelector("header");
    if (header && header.parentNode) {
      header.parentNode.insertBefore(this.container, header.nextSibling);
    } else {
      document.body.appendChild(this.container);
    }

    this.slider = this.container.querySelector("#tlSlider");
    this.timeLabel = this.container.querySelector("#tlValue");
    this.playBtn = this.container.querySelector("#tlPlayBtn");
  }

  initEvents() {
    this.slider?.addEventListener("input", (e) => {
      this.stopPlayback();
      const time = Number(e.target.value);
      this.model.setCurrentTime(time);
    });

    this.playBtn?.addEventListener("click", () => {
      if (this.playTimer) {
        this.stopPlayback();
      } else {
        this.startPlayback();
      }
    });
  }

  startPlayback() {
    if (!this.model.hasData) return;
    if (this.playBtn) this.playBtn.textContent = "⏸ Пауза";

    this.playTimer = setInterval(() => {
      const nextTime = this.model.currentTime + PLAYBACK_STEP_MINUTES;
      this.model.setCurrentTime(nextTime > DAY_MINUTES ? 0 : nextTime);
    }, PLAYBACK_INTERVAL_MS);
  }

  stopPlayback() {
    if (this.playTimer) {
      clearInterval(this.playTimer);
      this.playTimer = null;
    }
    if (this.playBtn) this.playBtn.textContent = "▶ Пуск";
  }

  syncUI() {
    if (!this.model.hasData) {
      this.stopPlayback();
      this.container?.classList.add("hidden");
      return;
    }

    this.container?.classList.remove("hidden");

    if (this.slider) {
      this.slider.min = "0";
      this.slider.max = String(DAY_MINUTES);
      this.slider.value = String(this.model.currentTime);
    }

    if (this.timeLabel) {
      const formatted = this.formatMinutes(this.model.currentTime);
      this.timeLabel.textContent = `${formatted} (${this.model.currentTime})`;
    }
  }

  formatMinutes(totalMinutes) {
    if (totalMinutes >= DAY_MINUTES) {
      return "24:00";
    }
    const hours = Math.floor(totalMinutes / 60);
    const mins = totalMinutes % 60;
    return `${String(hours).padStart(2, "0")}:${String(mins).padStart(2, "0")}`;
  }
}

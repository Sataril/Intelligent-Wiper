// pages/history/history.js - 历史记录页：雨量趋势图、统计、记录管理
const util = require('../../utils/util.js');
const app = getApp();

const STORAGE_KEY = 'wiper_history';
const MAX_HISTORY = app.globalData.maxHistorySize || 50;

Page({
  data: {
    historyList: [],
    stats: {
      total: 0,
      maxRain: 0,
      autoCount: 0,
      manualCount: 0,
    },
    showClearModal: false,
    chartReady: false,
    canvasWidth: 350,
  },

  canvasContext: null,
  canvasPixelWidth: 0,
  canvasPixelHeight: 0,

  onLoad() {
    this.setData({ canvasWidth: app.globalData.canvasWidth || 350 });
    this.loadHistory();
  },

  onShow() {
    this.recordCurrentData();
    this.loadHistory();
    setTimeout(() => {
      this.initAndDrawChart();
    }, 300);
  },

  onReady() {
    this.initAndDrawChart();
  },

  /**
   * 记录当前雨量数据到本地存储（存原始传感器数值）
   */
  recordCurrentData() {
    const props = app.globalData.latestProperties;

    if (props.rain === undefined && !Object.keys(props).length) return;

    const history = wx.getStorageSync(STORAGE_KEY) || [];
    const now = Date.now();

    // 仅去除同一时间（同一秒）的重复数据
    if (history.length > 0) {
      const last = history[history.length - 1];
      if (now === last.time) return;
    }

    const record = {
      id: util.generateId(),
      time: now,
      timeStr: util.formatTime(new Date(now)),
      rainRaw: props.rain !== undefined ? props.rain : 0,
      motorStatus: props.Motor_Status !== undefined ? props.Motor_Status : 0,
      isAutoMode: props.SwitchSignal !== undefined ? props.SwitchSignal : true,
      ctrlSignal: props.CtrlSignal !== undefined ? props.CtrlSignal : 0,
    };

    history.push(record);

    while (history.length > MAX_HISTORY) {
      history.shift();
    }

    wx.setStorageSync(STORAGE_KEY, history);
  },

  loadHistory() {
    const history = wx.getStorageSync(STORAGE_KEY) || [];
    const stats = this.calculateStats(history);

    this.setData({
      historyList: history.slice().reverse(),
      stats,
    });
  },

  /**
   * 计算统计信息（基于传感器原始值）
   */
  calculateStats(history) {
    if (history.length === 0) {
      return { total: 0, maxRain: 0, autoCount: 0, manualCount: 0 };
    }

    let maxRain = 0;
    let autoCount = 0;
    let manualCount = 0;

    history.forEach(record => {
      if (record.rainRaw > maxRain) maxRain = record.rainRaw;
      if (record.isAutoMode) {
        autoCount++;
      } else {
        manualCount++;
      }
    });

    return {
      total: history.length,
      maxRain,
      autoCount,
      manualCount,
    };
  },

  // ========== Canvas 图表（Y轴：传感器原始值 0-4096） ==========

  initAndDrawChart() {
    const query = wx.createSelectorQuery();
    query.select('#rainChart')
      .fields({ node: true, size: true })
      .exec((res) => {
        if (!res || !res[0] || !res[0].node) {
          this.drawChartFallback();
          return;
        }

        const canvas = res[0].node;
        const ctx = canvas.getContext('2d');
        const dpr = wx.getSystemInfoSync().pixelRatio;

        this.canvasPixelWidth = res[0].width;
        this.canvasPixelHeight = res[0].height;

        canvas.width = this.canvasPixelWidth * dpr;
        canvas.height = this.canvasPixelHeight * dpr;
        ctx.scale(dpr, dpr);

        this.canvasContext = ctx;
        this.setData({ chartReady: true });
        this.drawChart(ctx);
      });
  },

  drawChartFallback() {
    const ctx = wx.createCanvasContext('rainChart', this);
    this.canvasContext = ctx;
    this.canvasPixelWidth = app.globalData.canvasWidth || 350;
    this.canvasPixelHeight = 400;
    this.setData({ chartReady: true });
    this.drawChartLegacy(ctx);
  },

  /**
   * 绘制折线图 (Canvas 2D) — Y轴为传感器原始值 0-4096
   */
  drawChart(ctx) {
    const history = wx.getStorageSync(STORAGE_KEY) || [];
    const w = this.canvasPixelWidth;
    const h = this.canvasPixelHeight;

    if (!w || !h) return;

    const padding = { top: 30, right: 20, bottom: 50, left: 55 };
    const chartW = w - padding.left - padding.right;
    const chartH = h - padding.top - padding.bottom;

    ctx.clearRect(0, 0, w, h);
    ctx.fillStyle = '#ffffff';
    ctx.fillRect(0, 0, w, h);

    if (history.length === 0) {
      ctx.fillStyle = '#8e9eab';
      ctx.font = '14px sans-serif';
      ctx.textAlign = 'center';
      ctx.fillText('暂无历史数据', w / 2, h / 2);
      return;
    }

    const yMax = 4096;
    const ySteps = 4;
    const yStepVal = yMax / ySteps; // 1024

    // 网格线和Y轴标签
    ctx.strokeStyle = '#f0f4ff';
    ctx.lineWidth = 1;
    ctx.fillStyle = '#8e9eab';
    ctx.font = '10px sans-serif';
    ctx.textAlign = 'right';

    for (let i = 0; i <= ySteps; i++) {
      const y = padding.top + (chartH / ySteps) * i;
      const val = yMax - yStepVal * i;

      ctx.beginPath();
      ctx.moveTo(padding.left, y);
      ctx.lineTo(w - padding.right, y);
      ctx.stroke();

      ctx.fillText(val.toString(), padding.left - 8, y + 4);
    }

    // 数据点（使用传感器原始值 rainRaw）
    const points = history.map((record, index) => {
      const x = padding.left + (chartW / Math.max(1, history.length - 1)) * index;
      const y = padding.top + chartH - (record.rainRaw / yMax) * chartH;
      return { x, y, record, index };
    });

    // X轴标签
    const maxLabels = 8;
    const labelInterval = Math.max(1, Math.ceil(history.length / maxLabels));
    ctx.textAlign = 'center';
    ctx.fillStyle = '#8e9eab';
    ctx.font = '10px sans-serif';

    points.forEach((pt, i) => {
      if (i % labelInterval === 0 || i === history.length - 1) {
        const timeStr = pt.record.timeStr.split(' ')[1];
        ctx.fillText(timeStr, pt.x, h - padding.bottom + 20);
      }
    });

    // 坐标轴
    ctx.strokeStyle = '#ccd5e6';
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.moveTo(padding.left, padding.top + chartH);
    ctx.lineTo(w - padding.right, padding.top + chartH);
    ctx.stroke();
    ctx.beginPath();
    ctx.moveTo(padding.left, padding.top);
    ctx.lineTo(padding.left, padding.top + chartH);
    ctx.stroke();

    // 渐变填充
    if (points.length > 0) {
      const gradient = ctx.createLinearGradient(0, padding.top, 0, padding.top + chartH);
      gradient.addColorStop(0, 'rgba(61, 119, 255, 0.25)');
      gradient.addColorStop(1, 'rgba(61, 119, 255, 0.01)');

      ctx.beginPath();
      ctx.moveTo(points[0].x, padding.top + chartH);
      points.forEach(pt => ctx.lineTo(pt.x, pt.y));
      ctx.lineTo(points[points.length - 1].x, padding.top + chartH);
      ctx.closePath();
      ctx.fillStyle = gradient;
      ctx.fill();
    }

    // 折线
    ctx.strokeStyle = '#3d77ff';
    ctx.lineWidth = 2.5;
    ctx.lineJoin = 'round';
    ctx.lineCap = 'round';
    ctx.beginPath();
    points.forEach((pt, i) => {
      if (i === 0) ctx.moveTo(pt.x, pt.y);
      else ctx.lineTo(pt.x, pt.y);
    });
    ctx.stroke();

    // 数据点
    points.forEach(pt => {
      ctx.beginPath();
      ctx.arc(pt.x, pt.y, 3.5, 0, Math.PI * 2);
      ctx.fillStyle = '#3d77ff';
      ctx.fill();
      ctx.strokeStyle = '#fff';
      ctx.lineWidth = 1.5;
      ctx.stroke();
    });

    // 标题
    ctx.fillStyle = '#333';
    ctx.font = '13px sans-serif';
    ctx.textAlign = 'center';
    ctx.fillText('传感器数值变化趋势', w / 2, 18);
  },

  drawChartLegacy(ctx) {
    const history = wx.getStorageSync(STORAGE_KEY) || [];
    const w = this.canvasPixelWidth;
    const h = this.canvasPixelHeight;

    const padding = { top: 30, right: 20, bottom: 50, left: 55 };
    const chartW = w - padding.left - padding.right;
    const chartH = h - padding.top - padding.bottom;

    if (history.length === 0) {
      ctx.setFillStyle('#8e9eab');
      ctx.setFontSize(14);
      ctx.setTextAlign('center');
      ctx.fillText('暂无历史数据', w / 2, h / 2);
      ctx.draw();
      return;
    }

    const yMax = 4096;
    const ySteps = 4;
    const yStepVal = yMax / ySteps;

    ctx.setStrokeStyle('#f0f4ff');
    ctx.setLineWidth(1);
    for (let i = 0; i <= ySteps; i++) {
      const y = padding.top + (chartH / ySteps) * i;
      ctx.beginPath();
      ctx.moveTo(padding.left, y);
      ctx.lineTo(w - padding.right, y);
      ctx.stroke();
    }

    ctx.setFillStyle('#8e9eab');
    ctx.setFontSize(10);
    ctx.setTextAlign('right');
    for (let i = 0; i <= ySteps; i++) {
      const y = padding.top + (chartH / ySteps) * i;
      const val = yMax - yStepVal * i;
      ctx.fillText(val.toString(), padding.left - 8, y + 4);
    }

    const points = history.map((record, index) => {
      const x = padding.left + (chartW / Math.max(1, history.length - 1)) * index;
      const y = padding.top + chartH - (record.rainRaw / yMax) * chartH;
      return { x, y, record, index };
    });

    const maxLabels = 8;
    const labelInterval = Math.max(1, Math.ceil(history.length / maxLabels));
    ctx.setTextAlign('center');
    ctx.setFontSize(10);
    points.forEach((pt, i) => {
      if (i % labelInterval === 0 || i === history.length - 1) {
        const timeStr = pt.record.timeStr.split(' ')[1];
        ctx.fillText(timeStr, pt.x, h - padding.bottom + 20);
      }
    });

    ctx.setStrokeStyle('#ccd5e6');
    ctx.setLineWidth(1);
    ctx.beginPath();
    ctx.moveTo(padding.left, padding.top + chartH);
    ctx.lineTo(w - padding.right, padding.top + chartH);
    ctx.stroke();
    ctx.beginPath();
    ctx.moveTo(padding.left, padding.top);
    ctx.lineTo(padding.left, padding.top + chartH);
    ctx.stroke();

    ctx.setStrokeStyle('#3d77ff');
    ctx.setLineWidth(2.5);
    ctx.setLineJoin('round');
    ctx.setLineCap('round');
    ctx.beginPath();
    points.forEach((pt, i) => {
      if (i === 0) ctx.moveTo(pt.x, pt.y);
      else ctx.lineTo(pt.x, pt.y);
    });
    ctx.stroke();

    points.forEach(pt => {
      ctx.beginPath();
      ctx.arc(pt.x, pt.y, 3.5, 0, Math.PI * 2);
      ctx.setFillStyle('#3d77ff');
      ctx.fill();
      ctx.setStrokeStyle('#fff');
      ctx.setLineWidth(1.5);
      ctx.stroke();
    });

    ctx.setFillStyle('#333');
    ctx.setFontSize(13);
    ctx.setTextAlign('center');
    ctx.fillText('传感器数值变化趋势', w / 2, 18);

    ctx.draw();
  },

  showClearConfirm() {
    this.setData({ showClearModal: true });
  },

  hideClearModal() {
    this.setData({ showClearModal: false });
  },

  confirmClear() {
    wx.setStorageSync(STORAGE_KEY, []);
    this.setData({
      showClearModal: false,
      historyList: [],
      stats: { total: 0, maxRain: 0, autoCount: 0, manualCount: 0 },
    });
    setTimeout(() => {
      this.initAndDrawChart();
    }, 200);
    wx.showToast({ title: '历史记录已清空', icon: 'success' });
  },
});

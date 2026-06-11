// pages/index/index.js - 首页：系统概况
const util = require('../../utils/util.js');
const app = getApp();

Page({
  data: {
    isOnline: false,
    rainRaw: 0,
    rainPercent: 0,
    rainLevel: { level: 0, label: '无雨', color: '#8e9eab' },
    rainIcon: '/images/小雨.png',
    motorStatus: 0,
    motorStatusLabel: '停止',
    isAutoMode: true,
    ctrlSignal: 0,
    lastUpdateTime: '',
    loading: true,
  },

  uiTimer: null,

  onLoad() {
    this.syncFromGlobal();
    this.startUITimer();
  },

  onShow() {
    if (!this.uiTimer) {
      this.syncFromGlobal();
      this.startUITimer();
    }
  },

  onHide() {
    this.stopUITimer();
  },

  onUnload() {
    this.stopUITimer();
  },

  // 轻量 UI 刷新定时器（仅从 globalData 同步，不发起网络请求）
  startUITimer() {
    this.stopUITimer();
    this.uiTimer = setInterval(() => {
      this.syncFromGlobal();
    }, 5000);
  },

  stopUITimer() {
    if (this.uiTimer) {
      clearInterval(this.uiTimer);
      this.uiTimer = null;
    }
  },

  /**
   * 从全局数据同步到页面 UI
   */
  syncFromGlobal() {
    const g = app.globalData.latestData;
    if (!g || g.lastUpdateTime === '') {
      // 全局数据尚未就绪，保持 loading
      return;
    }
    this.setData({
      isOnline: g.isOnline,
      rainRaw: g.rainRaw,
      rainPercent: g.rainPercent,
      rainLevel: g.rainLevel,
      rainIcon: g.rainIcon,
      motorStatus: g.motorStatus,
      motorStatusLabel: g.motorStatusLabel,
      isAutoMode: g.isAutoMode,
      ctrlSignal: g.ctrlSignal,
      lastUpdateTime: g.lastUpdateTime,
      loading: false,
    });
  },

  /**
   * 手动刷新 — 触发立即拉取 OneNet 数据
   */
  onRefresh() {
    this.setData({ loading: true });
    app.fetchGlobalData().then(() => {
      this.syncFromGlobal();
      this.setData({ loading: false });
      wx.showToast({ title: '刷新成功', icon: 'success', duration: 1000 });
    }).catch(() => {
      this.setData({ loading: false });
      wx.showToast({ title: '网络请求失败', icon: 'none' });
    });
  },
});

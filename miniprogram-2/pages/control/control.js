// pages/control/control.js - 控制页：模式切换与电机调速
const onenet = require('../../utils/onenet.js');
const util = require('../../utils/util.js');
const app = getApp();

Page({
  data: {
    rainRaw: 0,
    rainPercent: 0,
    rainLevel: { level: 0, label: '无雨', color: '#8e9eab' },
    rainIcon: '/images/小雨.png',
    motorStatus: 0,
    motorStatusLabel: '停止',
    isAutoMode: true,
    ctrlSignal: 0,
    ctrlSignalLabel: '停止',
    sliderDisabled: true,
    sending: false,
    forcingReport: false,
    lastUpdateTime: '',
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

  // 轻量 UI 刷新定时器（仅从 globalData 同步）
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
   * 从全局数据同步
   */
  syncFromGlobal() {
    const g = app.globalData.latestData;
    if (!g || g.lastUpdateTime === '') return;

    this.setData({
      rainRaw: g.rainRaw,
      rainPercent: g.rainPercent,
      rainLevel: g.rainLevel,
      rainIcon: g.rainIcon,
      motorStatus: g.motorStatus,
      motorStatusLabel: g.motorStatusLabel,
      isAutoMode: g.isAutoMode,
      sliderDisabled: g.isAutoMode,
      ctrlSignal: g.ctrlSignal,
      ctrlSignalLabel: util.getMotorLabel(g.ctrlSignal),
      lastUpdateTime: g.lastUpdateTime,
    });
  },

  // ========== 以下为控制操作（需直接调用 OneNet API） ==========

  async onModeSwitch(e) {
    const newMode = e.detail.value;
    const modeText = newMode ? '自动模式' : '手动模式';

    console.log('══════════════════════════════════════');
    console.log('[模式切换] 触发');
    console.log('[模式切换] 当前页面状态: isAutoMode =', this.data.isAutoMode);
    console.log('[模式切换] 新值: SwitchSignal =', newMode, '(' + modeText + ')');
    console.log('[模式切换] 请求参数: { identifier: "SwitchSignal", value:', newMode, '}');
    console.log('[模式切换] OneNet 产品ID:', onenet.CONFIG.PRODUCT_ID, '设备:', onenet.CONFIG.DEVICE_NAME);

    wx.showLoading({ title: '切换中...', mask: true });

    try {
      const res = await onenet.setDeviceProperty('SwitchSignal', newMode);

      console.log('[模式切换] HTTP 响应完整数据:', JSON.stringify(res));
      console.log('[模式切换] res.code (成功=0):', res ? res.code : '无res');
      console.log('[模式切换] res.msg:', res ? res.msg : '无res');
      console.log('[模式切换] res.data (内层):', res ? JSON.stringify(res.data) : '无res');

      if (res && res.code === 0) {
        console.log('[模式切换] ✅ 成功! 已切换至' + modeText);
        this.setData({ isAutoMode: newMode, sliderDisabled: newMode });
        app.globalData.isAutoMode = newMode;
        app.globalData.latestData.isAutoMode = newMode;
        wx.hideLoading();
        wx.showToast({ title: `已切换至${modeText}`, icon: 'success' });
        app.fetchGlobalData();
      } else {
        console.log('[模式切换] ❌ 失败! code:', res ? res.code : '?', 'msg:', res ? res.msg : '?');
        wx.hideLoading();
        wx.showToast({ title: (res && res.msg) || '切换失败', icon: 'none' });
        this.setData({ isAutoMode: !newMode });
      }
    } catch (error) {
      console.log('[模式切换] ❌ 网络异常!');
      console.log('[模式切换] 异常详情:', JSON.stringify(error));
      console.log('[模式切换] error.errMsg:', error.errMsg);
      wx.hideLoading();
      wx.showToast({ title: '网络错误，切换失败', icon: 'none' });
      this.setData({ isAutoMode: !newMode });
    }
    console.log('══════════════════════════════════════');
  },

  onSliderChanging(e) {
    const val = e.detail.value;
    this.setData({
      ctrlSignal: val,
      ctrlSignalLabel: util.getMotorLabel(val),
    });
  },

  async onSliderChange(e) {
    const newSpeed = util.clampMotorSpeed(e.detail.value);
    if (this.data.sending) return;

    console.log('──────────────────────────────────────');
    console.log('[滑块调速] 触发');
    console.log('[滑块调速] 当前档位: CtrlSignal =', this.data.ctrlSignal, '(' + this.data.ctrlSignalLabel + ')');
    console.log('[滑块调速] 新档位: CtrlSignal =', newSpeed, '(' + util.getMotorLabel(newSpeed) + ')');
    console.log('[滑块调速] 请求参数: { identifier: "CtrlSignal", value:', newSpeed, '}');

    this.setData({ sending: true });
    wx.showLoading({ title: '发送指令...', mask: true });

    try {
      const res = await onenet.setDeviceProperty('CtrlSignal', newSpeed);

      console.log('[滑块调速] HTTP 响应完整数据:', JSON.stringify(res));
      console.log('[滑块调速] res.code (成功=0):', res ? res.code : '无res');
      console.log('[滑块调速] res.msg:', res ? res.msg : '无res');
      console.log('[滑块调速] res.data (内层):', res ? JSON.stringify(res.data) : '无res');

      wx.hideLoading();
      if (res && res.code === 0) {
        console.log('[滑块调速] ✅ 成功! 已设为' + util.getMotorLabel(newSpeed));
        this.setData({
          ctrlSignal: newSpeed,
          ctrlSignalLabel: util.getMotorLabel(newSpeed),
        });
        wx.showToast({ title: `已设为${util.getMotorLabel(newSpeed)}`, icon: 'success' });
        app.fetchGlobalData();
      } else {
        console.log('[滑块调速] ❌ 失败! code:', res ? res.code : '?', 'msg:', res ? res.msg : '?');
        wx.showToast({ title: (res && res.msg) || '设置失败', icon: 'none' });
      }
    } catch (error) {
      console.log('[滑块调速] ❌ 网络异常!');
      console.log('[滑块调速] 异常详情:', JSON.stringify(error));
      console.log('[滑块调速] error.errMsg:', error.errMsg);
      wx.hideLoading();
      wx.showToast({ title: '网络错误，设置失败', icon: 'none' });
    } finally {
      this.setData({ sending: false });
    }
    console.log('──────────────────────────────────────');
  },

  async onSpeedButtonTap(e) {
    const speed = parseInt(e.currentTarget.dataset.speed);

    if (this.data.sliderDisabled) {
      wx.showToast({ title: '请先切换到手动模式', icon: 'none' });
      return;
    }
    if (this.data.sending) return;

    console.log('──────────────────────────────────────');
    console.log('[按钮调速] 触发');
    console.log('[按钮调速] 当前档位: CtrlSignal =', this.data.ctrlSignal, '(' + this.data.ctrlSignalLabel + ')');
    console.log('[按钮调速] 新档位: CtrlSignal =', speed, '(' + util.getMotorLabel(speed) + ')');
    console.log('[按钮调速] 请求参数: { identifier: "CtrlSignal", value:', speed, '}');

    this.setData({ sending: true });
    wx.showLoading({ title: '发送指令...', mask: true });

    try {
      const res = await onenet.setDeviceProperty('CtrlSignal', speed);

      console.log('[按钮调速] HTTP 响应完整数据:', JSON.stringify(res));
      console.log('[按钮调速] res.code (成功=0):', res ? res.code : '无res');
      console.log('[按钮调速] res.msg:', res ? res.msg : '无res');
      console.log('[按钮调速] res.data (内层):', res ? JSON.stringify(res.data) : '无res');

      wx.hideLoading();
      if (res && res.code === 0) {
        console.log('[按钮调速] ✅ 成功! 已设为' + util.getMotorLabel(speed));
        this.setData({
          ctrlSignal: speed,
          ctrlSignalLabel: util.getMotorLabel(speed),
        });
        wx.showToast({ title: `已设为${util.getMotorLabel(speed)}`, icon: 'success' });
        app.fetchGlobalData();
      } else {
        console.log('[按钮调速] ❌ 失败! code:', res ? res.code : '?', 'msg:', res ? res.msg : '?');
        wx.showToast({ title: (res && res.msg) || '设置失败', icon: 'none' });
      }
    } catch (error) {
      console.log('[按钮调速] ❌ 网络异常!');
      console.log('[按钮调速] 异常详情:', JSON.stringify(error));
      console.log('[按钮调速] error.errMsg:', error.errMsg);
      wx.hideLoading();
      wx.showToast({ title: '网络错误，设置失败', icon: 'none' });
    } finally {
      this.setData({ sending: false });
    }
    console.log('──────────────────────────────────────');
  },

  /**
   * 强制上报按钮：通过 MQTT 协议向 ESP8266 发送命令并刷新数据
   */
  async onForceReport() {
    if (this.data.forcingReport) return;

    this.setData({ forcingReport: true });
    wx.showLoading({ title: '发送指令...', mask: true });

    const cmd = {
      action: 'force_report',
      timestamp: Date.now(),
    };

    console.log('══════════════════════════════════════');
    console.log('[强制上报] 触发');
    console.log('[强制上报] 命令内容:', JSON.stringify(cmd));
    console.log('[强制上报] 目标设备:', onenet.CONFIG.PRODUCT_ID, '/', onenet.CONFIG.DEVICE_NAME);

    try {
      const res = await onenet.sendCommand(cmd);

      console.log('[强制上报] API 响应:', JSON.stringify(res));
      console.log('[强制上报] res.code (成功=0):', res ? res.code : '无res');
      console.log('[强制上报] res.msg:', res ? res.msg : '无res');

      wx.hideLoading();

      if (res && res.code === 0) {
        console.log('[强制上报] ✅ 命令已通过 MQTT 下发');
        wx.showToast({ title: '指令已发送，正在刷新...', icon: 'success' });
        // 延迟 2 秒等硬件上报后再刷新
        setTimeout(() => {
          app.fetchGlobalData();
          console.log('[强制上报] 小程序数据已刷新');
        }, 2000);
      } else {
        console.log('[强制上报] ❌ 失败! code:', res ? res.code : '?', 'msg:', res ? res.msg : '?');
        wx.showToast({ title: (res && res.msg) || '指令发送失败', icon: 'none' });
      }
    } catch (error) {
      console.log('[强制上报] ❌ 网络异常!');
      console.log('[强制上报] 异常详情:', JSON.stringify(error));
      wx.hideLoading();
      wx.showToast({ title: '网络错误，发送失败', icon: 'none' });
    } finally {
      this.setData({ forcingReport: false });
    }
    console.log('══════════════════════════════════════');
  },
});

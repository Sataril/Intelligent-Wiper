// app.js
const onenet = require('./utils/onenet.js');
const util = require('./utils/util.js');

App({
  globalPollingTimer: null,

  onLaunch() {
    // 初始化本地存储
    const history = wx.getStorageSync('wiper_history') || [];
    if (history.length === 0) {
      wx.setStorageSync('wiper_history', []);
    }

    // 获取系统信息
    const systemInfo = wx.getSystemInfoSync();
    this.globalData.systemInfo = systemInfo;
    this.globalData.canvasWidth = systemInfo.windowWidth - 40;

    // 启动全局数据轮询（与单片机上报频率同步）
    this.startGlobalPolling();
  },

  onShow() {
    // 小程序从后台切回前台时恢复轮询
    if (!this.globalPollingTimer) {
      this.fetchGlobalData();
      this.startGlobalPolling();
    }
  },

  onHide() {
    // 小程序切到后台时暂停轮询，节省资源
    this.stopGlobalPolling();
  },

  globalData: {
    systemInfo: null,
    canvasWidth: 350,
    // 设备属性定义（与 OneNet 平台属性一致）
    // rain: 传感器原始值 0-4096 (int32)
    deviceDefinitions: [
      { identifier: "rain",         value: 0,     type: "int32" },
      { identifier: "Motor_Status", value: 0,     type: "int32" },
      { identifier: "SwitchSignal", value: true,  type: "bool"  },
      { identifier: "CtrlSignal",   value: 0,     type: "int32" },
    ],
    // 最近一次获取的原始属性数据
    latestProperties: {},
    // 页面可直接消费的已处理数据（由全局轮询更新）
    latestData: {
      rainRaw: 0,
      rainPercent: 0,
      rainLevel: { level: 0, label: '无雨', color: '#8e9eab' },
      rainIcon: '/images/小雨.png',
      motorStatus: 0,
      motorStatusLabel: '停止',
      isAutoMode: true,
      ctrlSignal: 0,
      isOnline: false,
      lastUpdateTime: '',
    },
    // 设备在线状态
    isOnline: false,
    // 控制模式: true=自动, false=手动
    isAutoMode: true,
    // 历史记录最大条数
    maxHistorySize: 50,
  },

  // ========== 全局轮询 ==========

  startGlobalPolling() {
    this.stopGlobalPolling();
    // 立即拉取一次
    this.fetchGlobalData();
    // 每5秒轮询（与单片机上报频率同步）
    this.globalPollingTimer = setInterval(() => {
      this.fetchGlobalData();
    }, 5000);
    console.log('全局数据轮询已启动，间隔 5000ms');
  },

  stopGlobalPolling() {
    if (this.globalPollingTimer) {
      clearInterval(this.globalPollingTimer);
      this.globalPollingTimer = null;
      console.log('全局数据轮询已停止');
    }
  },

  /**
   * 全局数据获取（唯一的 OneNet 通信入口）
   * 页面不应自行调用 OneNet API 获取数据，而是读取 globalData.latestData
   * 手动刷新时页面可调用此方法强制立即拉取
   */
  async fetchGlobalData() {
    try {
      const [online, properties] = await Promise.all([
        onenet.isDeviceOnline(),
        onenet.queryDeviceProperty(),
      ]);

      const latestData = { ...this.globalData.latestData };
      latestData.isOnline = online;
      latestData.lastUpdateTime = util.formatTime(new Date());

      // 更新原始属性映射
      const propMap = {};
      if (properties && properties.length > 0) {
        properties.forEach(item => {
          const def = this.globalData.deviceDefinitions.find(d => d.identifier === item.identifier);
          if (def) {
            const val = onenet.valueConverter(item.value, def.type);
            propMap[item.identifier] = val;

            // 处理各属性到页面数据
            switch (item.identifier) {
              case 'rain': {
                const percent = util.mapRainToPercent(val);
                const rainLevel = util.getRainLevel(percent);
                latestData.rainRaw = val;
                latestData.rainPercent = percent;
                latestData.rainLevel = rainLevel;
                latestData.rainIcon = util.getRainIcon(rainLevel.level);
                break;
              }
              case 'Motor_Status':
                latestData.motorStatus = val;
                latestData.motorStatusLabel = util.getMotorLabel(val);
                break;
              case 'SwitchSignal':
                latestData.isAutoMode = val;
                this.globalData.isAutoMode = val;
                break;
              case 'CtrlSignal':
                latestData.ctrlSignal = val;
                break;
            }
          }
        });
      }

      this.globalData.latestProperties = propMap;
      this.globalData.latestData = latestData;
      this.globalData.isOnline = online;

    } catch (error) {
      console.error("全局数据获取失败:", error);
    }
  },
});

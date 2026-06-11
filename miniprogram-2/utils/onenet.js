/**
 * OneNet IoT 平台通信模块
 * 封装设备属性查询、属性设置、设备状态查询等 API 调用
 */

const CONFIG = {
  // 鉴权信息（token）
  AUTH_INFO: "version=2022-05-01&res=userid%2F364459&et=1812655567&method=md5&sign=ADNtn0T3dY8LrRP0cQCGHg%3D%3D",
  // 产品ID
  PRODUCT_ID: "Amd4lzW5w8",
  // 设备名称
  DEVICE_NAME: "dev-001",
  // API 基础地址
  API_BASE_URL: "https://iot-api.heclouds.com",
};

/**
 * 值类型转换器
 * 将 OneNet API 返回的字符串值转换为正确的 JS 类型
 */
const valueConverter = (rawValue, type) => {
  switch (type) {
    case 'bool':
      return rawValue === 'true' || rawValue === true;
    case 'int32':
      return parseInt(rawValue, 10) || 0;
    case 'float':
      return parseFloat(rawValue) || 0.0;
    default:
      return rawValue;
  }
};

/**
 * 封装的 wx.request，返回 Promise，自动附加鉴权 header
 */
const wxRequest = (options) => {
  return new Promise((resolve, reject) => {
    wx.request({
      ...options,
      header: {
        'Authorization': CONFIG.AUTH_INFO,
        'content-type': 'application/json',
        ...options.header,
      },
      success: (res) => resolve(res),
      fail: (err) => reject(err)
    });
  });
};

/**
 * 查询设备最新属性
 * @returns {Promise<Array>} 属性数组，每个元素包含 identifier, value, time
 */
const queryDeviceProperty = async () => {
  const url = `${CONFIG.API_BASE_URL}/thingmodel/query-device-property?product_id=${CONFIG.PRODUCT_ID}&device_name=${CONFIG.DEVICE_NAME}`;

  try {
    const res = await wxRequest({ url, method: 'GET' });
    console.log("设备属性数据获取成功:", res.data);

    if (res.data.code === 0 && res.data.data) {
      return res.data.data;
    } else {
      console.warn("设备属性获取异常:", res.data.msg);
      return [];
    }
  } catch (error) {
    console.error("设备属性请求失败:", error);
    throw error;
  }
};

/**
 * 设置设备属性（下发控制指令到硬件）
 * @param {string} identifier - 属性标识符
 * @param {any} value - 属性值
 * @returns {Promise<Object>} API 响应
 */
const setDeviceProperty = async (identifier, value) => {
  const requestData = {
    product_id: CONFIG.PRODUCT_ID,
    device_name: CONFIG.DEVICE_NAME,
    params: { [identifier]: value }
  };

  try {
    const res = await wxRequest({
      url: `${CONFIG.API_BASE_URL}/thingmodel/set-device-property`,
      method: 'POST',
      data: requestData
    });
    console.log(`属性设置 [${identifier}=${value}] 返回:`, res.data);
    return res.data;
  } catch (error) {
    console.error("属性设置请求失败:", error);
    throw error;
  }
};

/**
 * 查询设备在线状态历史
 * @param {number} limit - 获取条数，默认1
 * @returns {Promise<Object>} 状态历史数据
 */
const queryDeviceStatus = async (limit = 1) => {
  const now = Date.now();
  const start_time = now - 7 * 24 * 60 * 60 * 1000; // 一周前
  const end_time = now;
  const url = `${CONFIG.API_BASE_URL}/device/status-history?product_id=${CONFIG.PRODUCT_ID}&device_name=${CONFIG.DEVICE_NAME}&start_time=${start_time}&end_time=${end_time}&limit=${limit}`;

  try {
    const res = await wxRequest({ url, method: 'GET' });
    return res.data;
  } catch (error) {
    console.error("设备状态请求失败:", error);
    throw error;
  }
};

/**
 * 检查设备是否在线
 * @returns {Promise<boolean>}
 */
const isDeviceOnline = async () => {
  try {
    const statusData = await queryDeviceStatus(1);
    if (statusData && statusData.data && statusData.data.list && statusData.data.list.length > 0) {
      return statusData.data.list[0].status === 1;
    }
    return false;
  } catch (error) {
    console.error("检查设备在线状态失败:", error);
    return false;
  }
};

/**
 * 通过 MQTT 协议向设备发送命令（强制上报数据）
 * 调用 OneNet 设备命令 API，平台通过 MQTT 下发至 $creq 主题
 * @param {Object|string} cmd - 命令内容（对象或字符串）
 * @returns {Promise<Object>} API 响应
 */
const sendCommand = async (cmd) => {
  // 将命令内容转为 JSON 字符串再 base64 编码
  const cmdStr = typeof cmd === 'object' ? JSON.stringify(cmd) : String(cmd);
  // 微信小程序不支持 btoa，手动实现 base64 编码
  const base64Content = base64Encode(cmdStr);

  const requestData = {
    product_id: CONFIG.PRODUCT_ID,
    device_name: CONFIG.DEVICE_NAME,
    content: base64Content,
  };

  try {
    const res = await wxRequest({
      url: `${CONFIG.API_BASE_URL}/device/command`,
      method: 'POST',
      data: requestData
    });
    console.log(`设备命令发送 [${cmdStr}] 返回:`, res.data);
    return res.data;
  } catch (error) {
    console.error("设备命令发送失败:", error);
    throw error;
  }
};

/**
 * 简易 base64 编码（微信小程序无 btoa）
 */
const base64Encode = (str) => {
  const chars = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/';
  let result = '';
  const bytes = [];
  for (let i = 0; i < str.length; i++) {
    const code = str.charCodeAt(i);
    if (code < 0x80) {
      bytes.push(code);
    } else if (code < 0x800) {
      bytes.push(0xc0 | (code >> 6), 0x80 | (code & 0x3f));
    } else {
      bytes.push(0xe0 | (code >> 12), 0x80 | ((code >> 6) & 0x3f), 0x80 | (code & 0x3f));
    }
  }
  for (let i = 0; i < bytes.length; i += 3) {
    const a = bytes[i];
    const b = i + 1 < bytes.length ? bytes[i + 1] : 0;
    const c = i + 2 < bytes.length ? bytes[i + 2] : 0;
    result += chars[a >> 2];
    result += chars[((a & 3) << 4) | (b >> 4)];
    result += i + 1 < bytes.length ? chars[((b & 15) << 2) | (c >> 6)] : '=';
    result += i + 2 < bytes.length ? chars[c & 63] : '=';
  }
  return result;
};

module.exports = {
  CONFIG,
  valueConverter,
  queryDeviceProperty,
  setDeviceProperty,
  queryDeviceStatus,
  isDeviceOnline,
  sendCommand,
};

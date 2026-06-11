/**
 * 通用工具函数
 */

const formatTime = date => {
  const year = date.getFullYear();
  const month = date.getMonth() + 1;
  const day = date.getDate();
  const hour = date.getHours();
  const minute = date.getMinutes();
  const second = date.getSeconds();

  return `${[year, month, day].map(formatNumber).join('/')} ${[hour, minute, second].map(formatNumber).join(':')}`;
};

const formatNumber = n => {
  n = n.toString();
  return n[1] ? n : `0${n}`;
};

/**
 * 将传感器原始值 (0-4096) 映射为百分比 (0-100)
 * @param {number} raw - 传感器原始值
 * @returns {number} 百分比 0-100
 */
const mapRainToPercent = (raw) => {
  return Math.round((raw / 4096) * 100);
};

/**
 * 根据潮湿度百分比返回雨量等级
 * @param {number} percent - 潮湿度百分比 (0-100)
 * @returns {{level: number, label: string, color: string}}
 *   0=无雨, 1=小雨, 2=中雨, 3=大雨
 */
const getRainLevel = (percent) => {
  if (percent < 20) {
    return { level: 0, label: '无雨', color: '#8e9eab' };
  } else if (percent < 40) {
    return { level: 1, label: '小雨', color: '#4ecdc4' };
  } else if (percent < 70) {
    return { level: 2, label: '中雨', color: '#ffb347' };
  } else {
    return { level: 3, label: '大雨', color: '#ff6b6b' };
  }
};

/**
 * 电机档位/状态标签映射
 * @param {number} status - 0/1/2/3
 * @returns {string}
 */
const getMotorLabel = (status) => {
  const labels = ['停止', '低速档位', '中速档位', '高速档位'];
  return labels[status] || '未知';
};

/**
 * 生成唯一ID（用于历史记录）
 */
const generateId = () => {
  return Date.now().toString(36) + Math.random().toString(36).substr(2, 6);
};

/**
 * 根据雨量等级返回对应图标路径
 * @param {number} level - 雨量等级 0=无雨, 1=小雨, 2=中雨, 3=大雨
 * @returns {string} 图标路径
 */
const getRainIcon = (level) => {
  const icons = [
    '/images/小雨.png',   // 0=无雨（降级显示小雨图标）
    '/images/小雨.png',   // 1=小雨
    '/images/中雨.png',   // 2=中雨
    '/images/暴雨.png',   // 3=大雨
  ];
  return icons[level] || icons[0];
};

/**
 * 将电机速度值限制在有效范围内
 * @param {number} value
 * @returns {number} 0-3
 */
const clampMotorSpeed = (value) => {
  return Math.max(0, Math.min(3, Math.round(value)));
};

module.exports = {
  formatTime,
  formatNumber,
  mapRainToPercent,
  getRainLevel,
  getRainIcon,
  getMotorLabel,
  generateId,
  clampMotorSpeed,
};

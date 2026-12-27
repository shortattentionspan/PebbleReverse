// The settings page. Defaults must match the ones in main.c.
function color(messageKey, label, defaultValue) {
  return {
    type: 'color',
    messageKey: messageKey,
    label: label,
    defaultValue: defaultValue,
    sunlight: true
  };
}

function section(title, items) {
  return {
    type: 'section',
    items: [{ type: 'heading', defaultValue: title }].concat(items)
  };
}

var BLACK = '000000';
var WHITE = 'FFFFFF';
var RED = 'FF0000';

module.exports = [
  { type: 'heading', defaultValue: 'Reverse Modern Minimal' },
  section('Dial', [
    color('BackgroundColor', 'Background', WHITE),
    color('NumeralsColor', 'Numbers', BLACK),
    color('MajorTicksColor', 'Major ticks', BLACK),
    color('MinorTicksColor', 'Minor ticks', BLACK),
    color('BadgeColor', 'Pebble name', BLACK)
  ]),
  section('Hands', [
    color('HourHandColor', 'Hour hand', BLACK),
    color('MinuteHandColor', 'Minute hand', BLACK),
    color('SecondHandColor', 'Second hand', RED),
    color('HandOutlineColor', 'Hand outline', WHITE)
  ]),
  section('Second hand', [
    {
      type: 'toggle',
      messageKey: 'SecondHandAlways',
      label: 'Always on',
      description: 'Uses more battery, because the watch updates every second.',
      defaultValue: false
    },
    {
      type: 'slider',
      messageKey: 'SecondHandSeconds',
      label: 'Seconds shown after a shake',
      description: 'Set to 0 to not show it. Has no effect when always on.',
      defaultValue: 35,
      min: 0,
      max: 40,
      step: 1
    }
  ]),
  section('Date and status', [
    color('DateWindowColor', 'Date window', BLACK),
    color('DateTextColor', 'Date text', WHITE),
    color('IconsColor', 'Battery and Bluetooth', BLACK),
    color('BluetoothLostColor', 'Bluetooth lost', RED)
  ]),
  { type: 'button', id: 'reset', defaultValue: 'Reset colors to default' },
  { type: 'submit', defaultValue: 'Save' }
];

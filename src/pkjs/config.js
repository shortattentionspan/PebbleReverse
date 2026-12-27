// The settings page. Defaults must match load_default_theme() in main.c.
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
  section('Date and status', [
    color('DateWindowColor', 'Date window', BLACK),
    color('DateTextColor', 'Date text', WHITE),
    color('IconsColor', 'Battery and Bluetooth', BLACK),
    color('BluetoothLostColor', 'Bluetooth lost', RED)
  ]),
  { type: 'button', id: 'reset', defaultValue: 'Reset colors to default' },
  { type: 'submit', defaultValue: 'Save' }
];

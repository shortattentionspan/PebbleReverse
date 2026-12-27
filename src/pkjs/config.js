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

// Red on color watches. The original Pebble would show it as white, which is
// invisible on the default background, so it gets black instead.
function redOrBlack(messageKey, label) {
  var red = color(messageKey, label, RED);
  var black = color(messageKey, label, BLACK);
  red.capabilities = ['COLOR'];
  black.capabilities = ['BW'];
  return [red, black];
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
    color('HandOutlineColor', 'Hand outline', WHITE)
  ].concat(redOrBlack('SecondHandColor', 'Second hand'))),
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
    {
      type: 'toggle',
      messageKey: 'ShowDate',
      label: 'Show date',
      description: 'When off, the 9 is shown instead. Either way, a shake shows the month and date for 4 seconds.',
      defaultValue: true
    },
    color('DateWindowColor', 'Date window', BLACK),
    color('DateTextColor', 'Date text', WHITE),
    color('IconsColor', 'Battery and Bluetooth', BLACK)
  ].concat(redOrBlack('BluetoothLostColor', 'Bluetooth lost'))),
  { type: 'button', id: 'reset', defaultValue: 'Reset colors to default' },
  { type: 'submit', defaultValue: 'Save' }
];

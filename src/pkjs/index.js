// Runs in the Pebble phone app. Clay shows the settings page, remembers the
// choices and sends them to the watch when the user taps Save.
var Clay = require('@rebble/clay');
var clayConfig = require('./config');
var customClay = require('./custom-clay');

module.exports = new Clay(clayConfig, customClay);

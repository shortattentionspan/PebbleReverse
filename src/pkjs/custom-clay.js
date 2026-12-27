// Runs inside the settings page, so it can't use anything from outside this function.
module.exports = function() {
  var clayConfig = this;

  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function() {
    clayConfig.getItemById('reset').on('click', function() {
      clayConfig.getItemsByType('color').forEach(function(item) {
        item.set(item.config.defaultValue);
      });
    });
  });
};

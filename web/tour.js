// El recorrido: cada pestaña pone su captura en la pantalla del aparato dibujado.
(function () {
  var tabs = Array.prototype.slice.call(document.querySelectorAll('.tab'));
  var screen = document.getElementById('tour-screen');
  if (!tabs.length || !screen) return;
  function select(tab, focus) {
    tabs.forEach(function (other) {
      var on = other === tab;
      other.setAttribute('aria-selected', on ? 'true' : 'false');
      other.tabIndex = on ? 0 : -1;
    });
    screen.src = tab.dataset.img;
    screen.alt = tab.dataset.alt;
    if (focus) tab.focus();
  }
  tabs.forEach(function (tab, index) {
    tab.addEventListener('click', function () { select(tab, false); });
    tab.addEventListener('keydown', function (event) {
      var step = event.key === 'ArrowDown' || event.key === 'ArrowRight' ? 1
        : event.key === 'ArrowUp' || event.key === 'ArrowLeft' ? -1 : 0;
      if (!step) return;
      event.preventDefault();
      select(tabs[(index + step + tabs.length) % tabs.length], true);
    });
  });
})();

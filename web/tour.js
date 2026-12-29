// El esquema de color de la pagina y el recorrido.
// Cada imagen con data-shot enseña la captura de ese nombre en el esquema que se esta viendo:
// las oscuras estan en img/ y las claras en img/claro/.
(function () {
  var root = document.documentElement;
  var base = root.dataset.img || 'img/';
  var tabs = Array.prototype.slice.call(document.querySelectorAll('.tab'));
  var screen = document.getElementById('tour-screen');
  var mode = document.querySelector('.mode');

  function light() { return root.dataset.theme === 'light'; }
  function path(shot, other) {
    return base + (light() !== Boolean(other) ? 'claro/' : '') + shot + '.png';
  }
  function selected() {
    return tabs.filter(function (tab) { return tab.getAttribute('aria-selected') === 'true'; })[0];
  }
  function show(tab) {
    if (!tab || !screen) return;
    screen.src = path(tab.dataset.shot, tab.hasAttribute('data-other'));
    screen.alt = tab.dataset.alt;
  }
  function paint() {
    Array.prototype.forEach.call(document.querySelectorAll('img[data-shot]'), function (image) {
      if (image !== screen) image.src = path(image.dataset.shot, false);
    });
    show(selected());
    if (mode) {
      // El boton dice a que esquema se pasa.
      mode.textContent = light() ? mode.dataset.dark : mode.dataset.light;
      mode.hidden = false;
    }
  }
  function select(tab, focus) {
    tabs.forEach(function (other) {
      var on = other === tab;
      other.setAttribute('aria-selected', on ? 'true' : 'false');
      other.tabIndex = on ? 0 : -1;
    });
    show(tab);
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
  if (mode) {
    mode.addEventListener('click', function () {
      root.dataset.theme = light() ? 'dark' : 'light';
      try { localStorage.setItem('corintia-tema', root.dataset.theme); } catch (error) {}
      paint();
    });
  }
  paint();
})();

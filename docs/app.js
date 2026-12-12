(() => {
  'use strict';
  const $ = (selector, scope = document) => scope.querySelector(selector);
  const all = (selector, scope = document) => Array.from(scope.querySelectorAll(selector));
  const html = document.documentElement;
  const main = $('#main');
  const pages = all('.page');
  const links = all('.nav-group a');
  const menuButton = $('.hamburger');
  const shade = $('.shade');
  const dialog = $('#search');
  const search = $('input', dialog);
  const matches = $('.matches');
  const filter = $('#api-search-input');
  const entries = all('.api details');
  const theme = $('.theme');
  const toast = $('.toast');
  let toastTimer;
  let activePage;
  let selected = 0;

  html.classList.add('js');
  function changeTheme(dark) {
    html.dataset.theme = dark ? 'dark' : 'light';
    theme.setAttribute('aria-pressed', String(dark));
  }
  try { changeTheme(localStorage.getItem('volt-mode') === 'dark'); }
  catch { changeTheme(false); }
  theme.addEventListener('click', () => {
    changeTheme(html.dataset.theme !== 'dark');
    try { localStorage.setItem('volt-mode', html.dataset.theme); } catch {}
  });

  function toggleMenu(open, restoreFocus = false) {
    document.body.classList.toggle('menu-open', open);
    menuButton.setAttribute('aria-expanded', String(open));
    shade.hidden = !open;
    main.inert = $('header').inert = $('.skip').inert = open;
    if (open) $('.close-nav').focus({preventScroll:true});
    else if (restoreFocus) menuButton.focus();
  }
  menuButton.addEventListener('click', () => toggleMenu(true));
  for (const control of [shade, $('.close-nav')]) {
    control.addEventListener('click', () => toggleMenu(false, true));
  }
  matchMedia('(max-width: 900px)').addEventListener('change', () => toggleMenu(false));

  const normalize = s => s.toLowerCase().replace(/[^a-z0-9]+/g, '');
  function filterApi() {
    let count = 0;
    const query = normalize(filter.value);
    for (const entry of entries) {
      entry.hidden = !normalize(entry.textContent).includes(query);
      if (!entry.hidden) count++;
    }
    $('.api-count').textContent = count ? count + ' of ' + entries.length + ' entries' : 'No matching methods or types. Try a shorter name.';
  }
  filter.addEventListener('input', filterApi);
  filterApi();

  // Keep chapter fragment links working with direct loads and browser history.
  function route(initial = false) {
    const target = document.getElementById(location.hash.slice(1));
    const page = target?.closest('article.page') || pages[0];
    if (dialog.open) dialog.close();
    toggleMenu(false);
    if (page.id === 'chapter-08' && (page !== activePage || target !== page)) {
      filter.value = '';
      filterApi();
    }
    if (target?.matches('details')) target.open = true;
    pages.forEach(p => p.hidden = p !== page);
    links.forEach(a => {
      if (a.hash === '#' + page.id) a.setAttribute('aria-current','page');
      else a.removeAttribute('aria-current');
    });
    activePage = page;
    document.title = page.dataset.title + ' · Volt Docs';
    if (!initial) main.focus({preventScroll:true});
    if (target && target !== page && page.contains(target)) {
      target.scrollIntoView({block:'start'});
    } else if (!initial || location.hash) {
      window.scrollTo(0,0);
    }
  }
  document.addEventListener('click', event => {
    const a = event.target.closest('a[href^="#"]');
    if (!a || event.ctrlKey || event.metaKey || event.altKey || event.shiftKey || event.button !== 0) return;
    event.preventDefault();
    if (a.hash === '#main') {
      main.focus({preventScroll:true});
      window.scrollTo(0,0);
      return;
    }
    if (location.hash === a.hash) route();
    else location.hash = a.hash;
  });
  window.addEventListener('hashchange', () => route());

  // Rank API signatures ahead of incidental mentions in examples.
  const index = [];
  function addEntry(id, title, group, body, methods = '') {
    index.push({id, title, group, titleKey:normalize(title), methods:normalize(methods), text:normalize(body)});
  }
  pages.forEach(page => {
    const title = page.dataset.title;
    addEntry(page.id,title,page.dataset.group,$('.lead', page)?.textContent || 'Volt Docs');
    for (const node of all('h2[id],details[id]', page)) {
      const name = $('summary code',node)?.textContent || node.textContent;
      let body = node.textContent;
      if (node.matches('h2')) {
        for (let sibling = node.nextElementSibling; sibling && !sibling.matches('h2,nav'); sibling = sibling.nextElementSibling) {
          body += ' ' + sibling.textContent;
        }
      }
      const signatures = all('.method code',node).map(c => c.textContent).join(' ');
      addEntry(node.id, name, title, body, signatures);
    }
  });
  function selectResult(i) {
    const results = all('a',matches);
    if (!results.length) return;
    selected = (i + results.length) % results.length;
    results.forEach((a,n) => a.toggleAttribute('data-selected', n === selected));
    results[selected].scrollIntoView({block:'nearest'});
  }
  function renderSearch() {
    const q = normalize(search.value);
    const score = entry => entry.titleKey.startsWith(q) ? 0 : entry.titleKey.includes(q) ? 1 : entry.methods.includes(q) ? 2 : 3;
    const results = q ? index.filter(e => score(e) < 3 || e.text.includes(q)).sort((a,b) => score(a) - score(b)) :
      index.filter(e => pages.some(p => p.id === e.id));
    matches.replaceChildren();
    for (const entry of results) {
      const a = document.createElement('a');
      const small = document.createElement('span');
      a.href = '#' + entry.id;
      small.textContent = entry.group;
      a.append(small,entry.title);
      matches.append(a);
    }
    if (!results.length) {
      const empty = document.createElement('p');
      empty.textContent = 'No results. Try “queue”, “SlotMap” or “allocate”.';
      matches.append(empty);
    }
    matches.scrollTop = 0;
    selectResult(0);
  }
  function openSearch() {
    toggleMenu(false);
    search.value = '';
    dialog.showModal();
    renderSearch();
    search.focus();
  }
  $('.search-trigger').addEventListener('click',openSearch);
  if (/Mac|iPhone|iPad/.test(navigator.platform)) $('.search-trigger kbd').textContent = '⌘ K';
  search.addEventListener('input',renderSearch);
  dialog.addEventListener('click', e => { if (e.target === dialog) dialog.close(); });
  $('button',dialog).addEventListener('click', () => dialog.close());
  document.addEventListener('keydown', e => {
    if ((e.metaKey || e.ctrlKey) && e.key.toLowerCase() === 'k') {
      e.preventDefault();
      if (dialog.open) dialog.close(); else openSearch();
    } else if (e.key === 'Escape' && dialog.open) {
      e.preventDefault();
      dialog.close();
    } else if (e.key === 'Escape' && !shade.hidden) toggleMenu(false,true);
    else if (e.target === search) {
      if (e.key === 'ArrowDown' || e.key === 'ArrowUp') {
        e.preventDefault();
        selectResult(selected + (e.key === 'ArrowDown' ? 1 : -1));
      } else if (e.key === 'Enter') {
        e.preventDefault();
        $('a[data-selected]',matches)?.click();
      }
    }
  });

  function announce(message) {
    toast.textContent = message;
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => { toast.textContent = ''; },2400);
  }
  for (const button of all('.copy')) {
    const code = $('code',button.closest('figure'));
    button.addEventListener('click', async () => {
      try {
        await navigator.clipboard.writeText(code.textContent);
        announce('Copied to clipboard');
      } catch {
        const range = document.createRange();
        range.selectNodeContents(code);
        const selection = window.getSelection();
        selection.removeAllRanges();
        selection.addRange(range);
        let copied = false;
        try { copied = document.execCommand?.('copy'); } catch {}
        if (copied) {
          selection.removeAllRanges();
          announce('Copied to clipboard');
        } else announce('Code selected. Use your copy shortcut.');
      }
    });
  }
  for (const code of all('code[data-lang="cpp"],code[data-lang="asm"]')) {
    const pieces = code.textContent.split(/(#include|<[^>\n]+\.hpp>|<[a-z]+>|'\\n'|"C"|\b(?:return|if|for|struct|auto|extern|and|mov|cmp|add|inc|ret|int|bool|void|float|volt|std|[A-Z]\w+|\d+)\b)/g);
    code.replaceChildren(...pieces.map((token,i) => {
      if (i % 2 === 0) return token;
      const span = document.createElement('span');
      span.className = /^[<"']/.test(token) ? 'str' : /^\d/.test(token) ? 'num' : /^([A-Z]|std|volt)/.test(token) ? 'type' : 'kw';
      span.textContent = token;
      return span;
    }));
  }
  const buttons = all('.choices button');
  const samples = all('.switcher figure');
  function selectCompiler(i) {
    buttons.forEach((b,n) => b.setAttribute('aria-pressed',String(n === i)));
    samples.forEach((sample,n) => sample.hidden = n !== i);
  }
  buttons.forEach((button,i) => button.addEventListener('click',() => selectCompiler(i)));
  selectCompiler(0);

  const workloads = $('#workload');
  function filterWorkloads() {
    let n = 0;
    for (const group of all('tbody[data-group]')) {
      group.hidden = workloads.value !== '' && group.dataset.group !== workloads.value;
      if (!group.hidden) n += group.rows.length - 1;
    }
    $('#result-count').textContent = n + ' measurements';
  }
  workloads.addEventListener('change',filterWorkloads);
  filterWorkloads();

  const ring = $('#ring');
  let head = 5, tail = 8;
  function updateQueue(op) {
    if (op === 'push' && tail - head < 8) tail++;
    if (op === 'pop' && tail > head) head++;
    if (op === 'reset') { head = 5; tail = 8; }
    const cells = Array.from({length:8},(_,i) => {
      const cell = document.createElement('span');
      const offset = (i - head) & 7;
      const occupied = offset < tail - head;
      cell.classList.toggle('filled', occupied);
      cell.textContent = occupied ? String(head + offset + 1) : '·';
      cell.title = 'Slot ' + i;
      return cell;
    });
    $('.cells',ring).replaceChildren(...cells);
    $('output',ring).textContent = 'head = ' + head + '  ·  tail = ' + tail + '  ·  ' + (tail - head) + '/8 occupied';
    $('[data-op="push"]',ring).disabled = tail - head === 8;
    $('[data-op="pop"]',ring).disabled = tail === head;
  }
  for (const b of all('button',ring)) b.addEventListener('click',() => updateQueue(b.dataset.op));
  updateQueue('reset');

  const slot = $('#slot');
  let generation = 1, alive = true;
  function updateSlot(op) {
    if (op === 'reset') { generation = 1; alive = true; }
    else { alive = !alive; if (alive) generation++; }
    const handle = alive ? '{0, ' + generation + '}' : 'vacant';
    const lookup = alive && generation === 1 ? '10' : 'nullopt';
    $('.slot-state',slot).textContent = 'Current slot: ' + handle + '  ·  try_get({0, 1}): ' + lookup;
    $('[data-op="cycle"]',slot).textContent = alive ? 'Destroy item' : 'Create item';
  }
  for (const b of all('button',slot)) b.addEventListener('click',() => updateSlot(b.dataset.op));
  updateSlot('reset');
  route(true);
})();

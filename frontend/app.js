'use strict';

const $ = s => document.querySelector(s);
const main = $('main'),
  modal = $('dialog'),
  nav = $('nav'),
  note = $('[role=status]');
const cats = ['', 'Вредоносное ПО', 'Фишинг', 'НСД', 'Утечка данных', 'DoS/DDoS', 'Нарушение политики', 'Прочее'];
const levels = ['', 'Низкий', 'Средний', 'Высокий', 'Критический'];
const states = ['', 'Новый', 'В работе', 'Устранён', 'Закрыт'];
const pages = ['Инциденты', 'Отчёты', 'Файлы', 'Журнал'];
let user,
  records = [],
  timer,
  current = 0,
  request = 0;
const esc = s => String(s).replaceAll('&', '&amp;').replaceAll('<', '&lt;').replaceAll('>', '&gt;').replaceAll('"', '&quot;');

function options(list, value, all) {
  let html = '';
  for (let i = 0; i < list.length; i++) {
    if (i === 0 && !all) continue;
    const selected = i === value ? 'selected' : '';
    html += `<option value="${i}" ${selected}>${list[i] || all}</option>`;
  }
  return html;
}
const button = (text, action, cls = '') => `<button type="button" class="${cls}" data-action="${action}">${text}</button>`;
const now = () => new Date(Date.now() - new Date().getTimezoneOffset() * 60000).toISOString().slice(0, 16);

function message(text) {
  if (modal.open) {
    modal.querySelector('output').textContent = text;
    return;
  }
  clearTimeout(timer);
  note.textContent = text;
  note.hidden = false;
  timer = setTimeout(() => note.hidden = true, 4200);
}

async function api(op, data = {}) {
  const res = await fetch('/api', {
    method: 'POST',
    headers: {
      'Content-Type': 'application/json',
      'X-App': 'incidents'
    },
    body: JSON.stringify({
      op,
      ...data
    })
  });
  if (res.status === 401) {
    location.reload();
    throw Error('Сеанс завершён');
  }
  const result = await res.json();
  if (!res.ok) throw Error(result.error || 'Ошибка сервера');
  return result;
}

function passwordFields(setup) {
  return `<label>${setup ? 'Новый пароль' : 'Пароль'}<input type="password" name="pwd" minlength="6" maxlength="64" autocomplete="${setup ? 'new' : 'current'}-password" required></label>
    ${setup ? '<small>Длина пароля — от 6 до 64 символов.</small><label>Повторите пароль<input type="password" name="again" autocomplete="new-password" required></label>' : ''}`;
}

function credentials(form) {
  const data = Object.fromEntries(new FormData(form));
  if ('again' in data && data.again !== data.pwd) throw Error('Пароли не совпадают');
  delete data.again;
  return data;
}

async function start() {
  const state = await api('state');
  if (state.user) return enter(state.user);
  showAuth(!state.configured);
}

function showAuth(register) {
  main.innerHTML = `<section class="auth panel">
    <div class="line">
    ${button('Вход', 'login', register ? '' : 'active')}
    ${button('Регистрация', 'register', register ? 'active' : '')}
    </div>
    <p>${register ? 'Логин — до 32 символов, латинские буквы, цифры и подчёркивание.' : 'Введите логин и пароль для входа в реестр.'}</p>
    <form><label>Логин<input name="name" autocomplete="username" pattern="[A-Za-z0-9_]{1,32}" maxlength="32" required autofocus></label>
    ${passwordFields(register)}
    ${register ? '<small>Реестр общий. Все пользователи могут добавлять, изменять и удалять записи.</small>' : ''}
    <button class="primary">${register ? 'Зарегистрироваться' : 'Войти'}</button></form></section>`;
  $('form').onsubmit = submit(async f => enter((await api(register ? 'register' : 'login', credentials(f))).user));
}

function submit(fn) {
  return async e => {
    e.preventDefault();
    const form = e.currentTarget,
      btn = form.querySelector('button.primary');
    if (btn.disabled) return;
    btn.disabled = true;
    try {
      await fn(form);
    } catch (err) {
      message(err.message);
    } finally {
      btn.disabled = false;
    }
  };
}

async function enter(name) {
  user = name;
  nav.hidden = false;
  $('#account').innerHTML = button(esc(user) + ' · Пароль', 'password') + button('Выйти', 'logout');
  await page(0);
}

function metric(title, count) {
  return `<div class="metric"><span class="muted">${title}</span> <b>${count}</b></div>`;
}

function stats() {
  let open = 0;
  let urgent = 0;
  for (const row of records) {
    const severity = row[4];
    const status = row[5];
    if (status < 3) {
      open++;
      if (severity >= 3) urgent++;
    }
  }
  let html = '<div class="stats">';
  html += metric('Всего инцидентов', records.length);
  html += metric('Открытые', open);
  html += metric('Срочные', urgent);
  html += metric('Завершённые', records.length - open);
  return html + '</div>';
}

function table(headers, body) {
  return `<div class="panel table"><table><thead><tr>${headers.map(h => '<th>' + h + '</th>').join('')}</tr></thead><tbody>${body}</tbody></table></div>`;
}

function listing(rows, readonly = false) {
  if (!rows.length) return '<div class="panel empty">Записей нет</div>';
  return table(['№', 'Инцидент', 'Критичность', 'Статус', 'Обнаружен', 'Ответственный'], rows.map((x, index) => `
    <tr><td class="muted">${index + 1}</td><td>${readonly ? esc(x[1]) : button(esc(x[1]), 'edit-' + x[0], 'link')}
    <small>${cats[x[3]]} · ${esc(x[7] || 'Актив не указан')}</small></td>
    <td>${levels[x[4]]}</td>
    <td>${states[x[5]]}</td>
    <td>${esc(x[6])}</td><td>${esc(x[9] || '—')}</td></tr>`).join(''));
}

function registry() {
  main.innerHTML += `<div class="filters">
    <input type="search" aria-label="Поиск" id="q" placeholder="Название или актив">
    <select id="cat" aria-label="Категория">${options(cats, 0, 'Все категории')}</select>
    <select id="lev" aria-label="Критичность от">${options(levels.map(s => s ? 'От уровня «' + s + '»' : ''), 0, 'Любая критичность')}</select>
    <select id="st" aria-label="Статус">${options(states, 0, 'Все статусы')}</select>
    <select id="sort" aria-label="Сортировка"><option value="0-">По убыванию</option><option value="0+">По возрастанию</option>${[[6, 'Дата'], [4, 'Критичность'], [5, 'Статус'], [1, 'Название']].map(([i, k]) => `<option value="${i}-">${k} ↓</option><option value="${i}+">${k} ↑</option>`).join('')}</select>
    <label>С<input id="from" type="date"></label><label>По<input id="to" type="date"></label>
    ${button('Сбросить', 'page-0')}</div><div id="results"></div>`;
  $('.filters').oninput = filter;
  filter();
}

function filter() {
  const query = $('#q').value.trim().toLowerCase();
  const category = Number($('#cat').value);
  const minLevel = Number($('#lev').value);
  const status = Number($('#st').value);
  const from = $('#from').value;
  const to = $('#to').value;
  const result = $('#results');
  if (records.length === 0) {
    result.innerHTML = `<section class="panel empty"><h2>Реестр пока пуст</h2><p>Добавьте первый инцидент или загрузите семь учебных записей.</p>${button('Загрузить примеры', 'demo')}</section>`;
    return;
  }
  const rows = [];
  for (const row of records) {
    const title = row[1].toLowerCase();
    const asset = row[7].toLowerCase();
    const date = row[6].slice(0, 10);
    if (!title.includes(query) && !asset.includes(query)) continue;
    if (category && row[3] !== category) continue;
    if (row[4] < minLevel) continue;
    if (status && row[5] !== status) continue;
    if (from && date < from) continue;
    if (to && date > to) continue;
    rows.push(row);
  }
  const sort = $('#sort').value;
  const column = Number(sort[0]);
  const descending = sort[1] === '-';
  rows.sort(function (a, b) {
    const left = String(a[column]);
    const right = String(b[column]);
    const order = left.localeCompare(right, 'ru', {
      numeric: true
    });
    return descending ? -order : order;
  });
  result.innerHTML = listing(rows) + `<p>Показано ${rows.length} из ${records.length}</p>`;
}

function reportGroup(title, counts) {
  let html = `<section class="panel"><h2>${title}</h2>`;
  if (!records.length) html += 'Нет данных';
  for (const name of Object.keys(counts).sort()) {
    const count = counts[name];
    const percent = Math.round(count * 100 / records.length);
    html += `<div class="bar">${esc(name)}<b>${count} · ${percent}%</b></div>`;
  }
  return html + '</section>';
}

function report() {
  let oldest = null;
  const categories = {},
    severity = {},
    statuses = {},
    months = {};
  for (const row of records) {
    const category = cats[row[3]];
    const level = levels[row[4]];
    const status = states[row[5]];
    const month = row[6].slice(0, 7);
    categories[category] = (categories[category] || 0) + 1;
    severity[level] = (severity[level] || 0) + 1;
    statuses[status] = (statuses[status] || 0) + 1;
    months[month] = (months[month] || 0) + 1;
    if (row[5] < 3 && (!oldest || row[6] < oldest[6])) oldest = row;
  }
  let html = stats();
  if (oldest) {
    html += `<p>Самый давний открытый инцидент — «${esc(oldest[1])}» от ${esc(oldest[6])}</p><br>`;
  }
  html += '<div class="grid">';
  html += reportGroup('По категориям', categories);
  html += reportGroup('По критичности', severity);
  html += reportGroup('По статусу', statuses);
  html += reportGroup('По месяцам', months);
  main.innerHTML += html + '</div>';
}

function showLog(rows) {
  let html = '';
  for (const [date, login, action] of rows) {
    const text = action.replace(/^(Добавлена|Удалена|Изменена) запись № \d+$/, '$1 запись');
    html += `<tr><td>${esc(date)}</td><td>${esc(login)}</td><td>${esc(text)}</td></tr>`;
  }
  main.innerHTML += table(['Дата и время', 'Пользователь', 'Действие'], html);
}

async function page(i) {
  const seq = ++request;
  current = i;
  nav.innerHTML = pages.map((s, j) => button(s, 'page-' + j, i === j ? 'active' : '')).join('');
  main.innerHTML = '<p>Загрузка…</p>';
  const data = await api(i === 3 ? 'log' : 'list');
  if (seq !== request) return;
  if (i !== 3) records = data;
  main.innerHTML = `<div class="line title"><h1>${['Реестр инцидентов', 'Сводный отчёт', 'Файлы и данные', 'Журнал действий'][i]}</h1>
    ${i === 0 ? button('Добавить инцидент', 'new', 'primary') : button('Обновить', 'page-' + i)}</div>`;
  if (i === 0) registry();
  if (i === 1) report();
  if (i === 2) main.innerHTML += `<div class="grid"><section class="panel"><h2>Резервная копия</h2>
    <p>При восстановлении все текущие записи заменяются записями из резервной копии.</p>
    <div class="line">${button('Создать копию', 'backup', 'primary') + button('Восстановить', 'restore')}</div></section>
    <section class="panel"><h2>Срочные инциденты</h2><p>В список попадут открытые записи высокой и критической важности.</p>
    <div class="line">${button('Сформировать список', 'urgent', 'primary') + button('Просмотреть', 'snapshot')}</div></section>
    <section class="panel"><h2>Отчёт по всем инцидентам</h2><p>Все записи реестра в формате JSON.</p>${button('Открыть отчёт', 'export', 'primary')}</section>
    <section class="panel"><h2>Учебные данные</h2><p>Семь примеров для проверки фильтров и отчётов.</p>${button('Загрузить примеры', 'demo')}</section></div><br><div id="snapshot"></div>`;
  if (i === 3) showLog(data);
}

function exportWindow(rows) {
  const items = rows.map((x, i) => ({
    '№': i + 1,
    'Название': x[1],
    'Описание': x[2],
    'Категория': cats[x[3]],
    'Критичность': levels[x[4]],
    'Статус': states[x[5]],
    'Обнаружен': x[6],
    'Актив': x[7],
    'Кто сообщил': x[8],
    'Ответственный': x[9],
    'Принятые меры': x[10]
  }));
  const data = {
    'Дата формирования': new Date().toISOString(),
    'Всего инцидентов': items.length,
    'Инциденты': items
  };
  dialog('Отчёт по всем инцидентам', '<p>Всего инцидентов: ' + items.length + '. В отчёт войдут все записи без учёта фильтров.</p>', () => {
    const file = new Blob([JSON.stringify(data, null, 2)], {
      type: 'application/json;charset=utf-8'
    });
    const link = document.createElement('a');
    link.href = URL.createObjectURL(file);
    link.download = 'Инциденты_' + now().slice(0, 10) + '.json';
    document.body.append(link);
    link.click();
    link.remove();
    setTimeout(() => URL.revokeObjectURL(link.href), 30000);
    modal.close();
  });
  modal.querySelector('button.primary').textContent = 'Скачать JSON';
}

function dialog(title, body, save, extra = '') {
  modal.innerHTML = `<form><h2>${title}</h2>${body}<output class="danger"></output>
    <div class="actions">${extra}${button('Отмена', 'close')}<button class="primary">Сохранить</button></div></form>`;
  modal.querySelector('form').onsubmit = submit(save);
  modal.showModal();
}

function edit(x = [0, '', '', 7, 2, 1, now(), '', '', user, '']) {
  const input = (i, name, max, attrs = '') => `<label class="${[1, 2, 10].includes(i) ? 'full' : ''}">${name}
    <input name="f${i}" value="${esc(x[i])}" maxlength="${max}" ${attrs}></label>`;
  const select = (i, name, values) => `<label>${name}<select name="f${i}">${options(values, x[i])}</select></label>`;
  dialog(x[0] ? 'Редактирование инцидента' : 'Новый инцидент', '<div class="grid">' + input(1, 'Название', 60, 'required') + input(2, 'Описание', 120) + select(3, 'Категория', cats) + select(4, 'Критичность', levels) + select(5, 'Статус', states) + input(6, 'Обнаружен', 16, 'type="datetime-local" required min="2000-01-01T00:00" max="2100-12-31T23:59"') + input(7, 'Актив', 40) + input(8, 'Кто сообщил', 30) + input(9, 'Ответственный', 30) + input(10, 'Принятые меры', 80) + '</div>', async form => {
    const fields = new FormData(form);
    const row = x.map((v, i) => i === 0 ? v : fields.get('f' + i).trim());
    for (const i of [3, 4, 5]) row[i] = Number(row[i]);
    row[6] = row[6].replace('T', ' ');
    await api('save', {
      row
    });
    modal.close();
    await page(0);
    message('Запись сохранена');
  }, x[0] ? button('Удалить', 'delete-' + x[0], 'danger') : '');
  modal.querySelector('[name=f6]').value = x[6].replace(' ', 'T');
}
const confirmations = {
  demo: 'Добавить семь учебных записей? При повторной загрузке появятся дубликаты.',
  backup: 'Сохранить текущий реестр? Предыдущая копия будет заменена.',
  urgent: 'Обновить файл срочных инцидентов? Предыдущий файл будет заменён.'
};

async function action(code) {
  const [op, id] = code.split('-');
  if (op === 'login' || op === 'register') return showAuth(op === 'register');
  if (op === 'page') return page(+id);
  if (op === 'new') return edit();
  if (op === 'edit') return edit(records.find(r => r[0] === +id));
  if (op === 'close') return modal.close();
  if (op === 'logout') {
    await api('logout');
    location.reload();
    return;
  }
  if (op === 'password') return dialog('Смена пароля', '<label>Текущий пароль<input name="old" type="password" autocomplete="current-password" required></label>' + passwordFields(true), async f => {
    await api('password', credentials(f));
    modal.close();
    message('Пароль изменён');
  });
  if (op === 'delete') {
    if (!confirm('Удалить инцидент «' + records.find(x => x[0] === +id)[1] + '»?')) return;
    await api('delete', {
      id: +id
    });
    modal.close();
    await page(0);
    message('Запись удалена');
    return;
  }
  if (op === 'restore') {
    const {
      count,
      digest
    } = await api('preview');
    const question = count ? 'Заменить весь общий реестр копией? Записей в копии: ' + count + '.' : 'Копия пустая. Удалить все инциденты из общего реестра?';
    if (!confirm(question + '\nВсе изменения после создания копии будут потеряны для всех пользователей.')) return;
    await api('restore', {
      digest
    });
    await page(0);
    message('Реестр восстановлен. Записей: ' + count);
    return;
  }
  if (op === 'export') return exportWindow(await api('list'));
  if (op === 'snapshot') {
    const rows = await api(op);
    if ($('#snapshot')) $('#snapshot').innerHTML = listing(rows, true);
    return;
  }
  if (confirmations[op] && confirm(confirmations[op])) {
    await api(op);
    await page(op === 'demo' ? 0 : current);
    message({
      demo: 'Добавлено семь примеров',
      backup: 'Копия сохранена',
      urgent: 'Список сформирован'
    }[op]);
  }
}
document.addEventListener('click', async e => {
  const btn = e.target.closest('[data-action]');
  if (!btn || btn.disabled) return;
  btn.disabled = true;
  try {
    await action(btn.dataset.action);
  } catch (err) {
    message(err.message);
  } finally {
    btn.disabled = false;
  }
});
start().catch(err => {
  main.innerHTML = '<section class="panel"><h2>Не удалось открыть реестр</h2><p></p><button>Повторить</button></section>';
  $('main p').textContent = err.message;
  $('main button').onclick = () => location.reload();
});

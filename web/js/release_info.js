function compareReleaseVersions(release, installed) {
  const parse = value => /^v?(\d+)\.(\d+)\.(\d+)$/.exec(value.trim());
  const a = parse(release), b = parse(installed);
  if (!a || !b) return null;
  for (let i = 1; i <= 3; i++) {
    if (Number(a[i]) !== Number(b[i])) return Number(a[i]) > Number(b[i]) ? 1 : -1;
  }
  return 0;
}

// Release text stays in the browser. Render only the Markdown used in changeNew.md.
function renderReleaseNotes(container, body, lang) {
  container.replaceChildren();
  const notes = body.split(/^## Projekt unterstützen · Support this project/m)[0];
  const sections = notes.split(/^## (Deutsch|English)\s*$/m);
  const index = sections.indexOf(lang === 'de' ? 'Deutsch' : 'English');
  const text = sections[index > 0 ? index + 1 : sections.length - 1];
  function add(parent, tag, content) {
    const element = document.createElement(tag);
    parent.append(element);
    for (const part of content.split(/(\[[^\]]+\]\(https:\/\/github\.com\/[^)]+\)|\*\*[^*]+\*\*|`[^`]+`)/g)) {
      const link = /^\[(.+)\]\((https:\/\/github\.com\/.+)\)$/.exec(part);
      if (link) {
        const a = document.createElement('a');
        a.href = link[2];
        a.target = '_blank';
        a.rel = 'noopener noreferrer';
        a.textContent = link[1];
        element.append(a);
      } else if (part.startsWith('**') && part.endsWith('**')) {
        const strong = document.createElement('strong');
        strong.textContent = part.slice(2, -2);
        element.append(strong);
      } else element.append(part.replace(/^`(.+)`$/, '$1'));
    }
  }
  let list;
  for (const line of text.trim().split(/\r?\n/)) {
    if (!line.trim()) continue;
    const change = /^[-*] \*\*(.+?)\*\*\s+(.+)/.exec(line);
    if (change) {
      const row = document.createElement('details');
      add(row, 'summary', change[1]);
      add(row, 'p', change[2]);
      container.append(row);
    } else if (/^[-*] /.test(line)) {
      if (!list) list = container.appendChild(document.createElement('ul'));
      add(list, 'li', line.slice(2));
      continue;
    } else if (/^#+ /.test(line)) add(container, 'h4', line.replace(/^#+ /, ''));
    else add(container, 'p', line);
    list = null;
  }
}

document.addEventListener('DOMContentLoaded', () => {
  const get = id => document.getElementById(id);
  const version = get('p00_version');
  const heart = get('project_heart');
  const dialog = get('release_dialog');
  const support = get('support_dialog');
  const refresh = get('release_check');
  const repo = dialog.dataset.repo;
  const key = 'release:' + repo;
  const ttl = 6 * 60 * 60 * 1000;
  let latest, failed = false;
  let renderedRelease, renderedLanguage;

  function render() {
    const lang = document.documentElement.lang === 'de' ? 'de' : 'en';
    const t = entry => entry[lang];
    const installed = version.textContent.trim();
    const order = compareReleaseVersions(latest?.tag || '', installed);
    version.classList.toggle('has-update', order === 1);
    version.title = order === 1 ? t(user_translations.release_new) : t(user_translations.release_title);
    version.setAttribute('aria-label', installed ? installed + ' · ' + version.title : version.title);
    heart.title = t(user_translations.support_project);
    heart.setAttribute('aria-label', heart.title);
    for (const button of document.querySelectorAll('.info-close')) button.setAttribute('aria-label', t(lib_translations.close));
    if (!dialog.open) return;

    get('release_installed').textContent = installed || '—';
    const message = refresh.disabled ? user_translations.release_busy :
      failed ? user_translations.release_error : !latest?.tag ? user_translations.release_none :
      order === 1 ? user_translations.release_new : order === 0 ? user_translations.release_current :
      order === -1 ? user_translations.release_ahead : user_translations.release_unknown;
    get('release_status').textContent = t(message);
    get('release_status').classList.toggle('has-update', order === 1);
    get('release_checked').textContent = latest ? t(user_translations.release_checked) + ' ' + new Date(latest.time).toLocaleString(lang) : '';
    get('release_content').hidden = !latest?.tag;
    if (!latest?.tag) {
      get('release_notes').replaceChildren();
    } else if (renderedRelease !== latest || renderedLanguage !== lang) {
      renderedRelease = latest;
      renderedLanguage = lang;
      get('release_tag').textContent = latest.tag;
      get('release_date').textContent = latest.date ? new Date(latest.date).toLocaleDateString(lang) : '';
      const notes = get('release_notes');
      renderReleaseNotes(notes, latest.body, lang);
      if (!notes.childElementCount) notes.textContent = t(user_translations.release_empty);
    }
  }

  async function check(force = false) {
    if (refresh.disabled) return;
    try {
      if (force) localStorage.removeItem(key);
      else {
        const cache = JSON.parse(localStorage.getItem(key));
        const age = Date.now() - cache?.time;
        if (age >= 0 && age < ttl && typeof cache.tag === 'string' && typeof cache.body === 'string') {
          latest = cache;
          failed = false;
          render();
          return;
        }
      }
    } catch { /* Storage may be disabled. */ }
    refresh.disabled = true;
    latest = null;
    renderedRelease = null;
    render();
    const controller = new AbortController();
    const timeout = setTimeout(() => controller.abort(), 10000);
    try {
      const response = await fetch('https://api.github.com/repos/' + repo + '/releases/latest', {
        signal: controller.signal, credentials: 'omit', referrerPolicy: 'no-referrer', cache: 'no-store'
      });
      if (!response.ok && response.status !== 404) throw new Error();
      const data = response.ok ? await response.json() : {};
      if (response.ok && (!data.tag_name || typeof data.tag_name !== 'string' || data.prerelease || data.draft)) throw new Error();
      latest = { time: Date.now(), tag: data.tag_name || '', date: data.published_at, body: typeof data.body === 'string' ? data.body : '' };
      failed = false;
      try { localStorage.setItem(key, JSON.stringify(latest)); } catch { /* Keep in memory. */ }
    } catch {
      failed = true;
    } finally {
      clearTimeout(timeout);
      refresh.disabled = false;
      render();
    }
  }

  version.addEventListener('click', () => {
    dialog.showModal();
    if (latest && Date.now() - latest.time >= ttl) check();
    else render();
  });
  heart.addEventListener('click', () => support.showModal());
  for (const button of document.querySelectorAll('.info-close')) button.addEventListener('click', () => button.closest('dialog').close());
  refresh.addEventListener('click', () => check(true));
  get('release_tools').addEventListener('click', () => {
    dialog.close();
    document.querySelector('.nav-list a[data-tab="tab11"]').click();
    get('github-update-info')?.scrollIntoView({ block: 'center', behavior: 'smooth' });
    get('p11_check_git_btn')?.focus({ preventScroll: true });
  });
  new MutationObserver(render).observe(version, { childList: true, characterData: true, subtree: true });
  new MutationObserver(render).observe(document.documentElement, { attributes: true, attributeFilter: ['lang'] });
  document.addEventListener('visibilitychange', () => {
    if (!document.hidden && latest && Date.now() - latest.time >= ttl) check();
  });
  check();
});

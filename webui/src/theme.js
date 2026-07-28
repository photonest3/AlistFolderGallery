// Centralized theme handling: system / light / dark.
export function applyTheme(mode) {
  const root = document.documentElement
  if (mode === 'system') {
    const dark = window.matchMedia('(prefers-color-scheme: dark)').matches
    root.setAttribute('data-theme', dark ? 'dark' : 'light')
  } else {
    root.setAttribute('data-theme', mode)
  }
  localStorage.setItem('photonest-theme', mode)
}

export function currentTheme() {
  return localStorage.getItem('photonest-theme') || 'system'
}

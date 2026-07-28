// Thin API client. In dev (Vite) /api is proxied to the C++ server on :8080.
// In production the C++ server serves both the SPA and the API on :8080,
// so the same relative base works.
const API_BASE = '/api'

async function request(method, path, body, params) {
  let url = API_BASE + path
  if (params) {
    const qs = new URLSearchParams(params).toString()
    if (qs) url += '?' + qs
  }
  const opts = { method, headers: {} }
  if (body !== undefined) {
    opts.headers['Content-Type'] = 'application/json'
    opts.body = JSON.stringify(body)
  }
  const res = await fetch(url, opts)
  if (!res.ok) {
    let detail = ''
    try { detail = await res.text() } catch (e) { /* ignore */ }
    throw new Error(`HTTP ${res.status} ${res.statusText} ${detail}`)
  }
  const ct = res.headers.get('content-type') || ''
  return ct.includes('application/json') ? res.json() : res
}

export const api = {
  // Library / dashboard
  getStatus: () => request('GET', '/status'),

  // Galleries (albums)
  listGalleries: () => request('GET', '/galleries'),
  getGallery: (id) => request('GET', `/galleries/${encodeURIComponent(id)}`),

  // Images
  listImages: (galleryId, params) => request('GET', `/galleries/${encodeURIComponent(galleryId)}/images`, undefined, params),
  getImage: (id) => request('GET', `/images/${encodeURIComponent(id)}`),
  search: (q, params) => request('GET', '/search', undefined, { q, ...params }),

  // Uploads
  uploadImage: (galleryId, file, onProgress) => upload(`/galleries/${encodeURIComponent(galleryId)}/images`, file, onProgress),

  // Feature flags (chrome://flags style)
  getFlags: () => request('GET', '/flags'),
  setFlags: (flags) => request('POST', '/flags', flags)
}

// Image bytes are streamed (possibly decrypted .krf) by the C++ server.
export function imageUrl(id, kind = 'thumb') {
  return `${API_BASE}/images/${encodeURIComponent(id)}/${kind}`
}

async function upload(path, file, onProgress) {
  return new Promise((resolve, reject) => {
    const xhr = new XMLHttpRequest()
    xhr.open('POST', API_BASE + path)
    xhr.upload.onprogress = (e) => {
      if (onProgress && e.lengthComputable) onProgress(e.loaded / e.total)
    }
    xhr.onload = () => {
      if (xhr.status >= 200 && xhr.status < 300) {
        try { resolve(JSON.parse(xhr.responseText)) } catch { resolve(xhr.responseText) }
      } else {
        reject(new Error(`HTTP ${xhr.status}`))
      }
    }
    xhr.onerror = () => reject(new Error('network error'))
    const form = new FormData()
    form.append('file', file)
    xhr.send(form)
  })
}

import { ref } from 'vue'

export interface HashRoute {
  page: string
  params: URLSearchParams
}

/**
 * Parse a URL hash such as `#/items?server=Server1` or `#/items`.
 */
export function parseHashRoute(rawHash: string = window.location.hash): HashRoute {
  const hash = rawHash.startsWith('#') ? rawHash.slice(1) : rawHash
  const separatorIndex = hash.indexOf('?')
  const rawPath = separatorIndex === -1 ? hash : hash.slice(0, separatorIndex)
  const rawQuery = separatorIndex === -1 ? '' : hash.slice(separatorIndex + 1)

  const params = new URLSearchParams(rawQuery)
  const page = rawPath.replace(/^\/+|\/+$/g, '')

  return { page, params }
}

/**
 * Build a shareable hash route string from a page name and optional parameters.
 */
export function buildHashRoute(
  page: string,
  params?: Record<string, string | undefined> | URLSearchParams,
): string {
  const searchParams =
    params instanceof URLSearchParams ? new URLSearchParams(params) : new URLSearchParams()

  if (params && !(params instanceof URLSearchParams)) {
    for (const [key, value] of Object.entries(params)) {
      if (value !== undefined && value !== '') {
        searchParams.set(key, value)
      }
    }
  }

  const cleanPage = page.replace(/^\/+|\/+$/g, '')
  const queryString = searchParams.toString()

  if (!cleanPage) {
    return queryString ? `#/?${queryString}` : '#/'
  }

  return queryString ? `#/${cleanPage}?${queryString}` : `#/${cleanPage}`
}

/**
 * The `server` parameter of the current route, kept reactive so that links to
 * other pages can carry the chosen server along.
 */
export const currentServerParam = ref(parseHashRoute().params.get('server') ?? undefined)

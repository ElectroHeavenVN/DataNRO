import moment from 'moment'
import type { ServerOption, SmallImgEntry, SortBy } from '../types/data'
import { buildHashRoute, currentServerParam, parseHashRoute } from './hashRoute'

export const DEFAULT_PAGE_SIZE = 30

export const TEAMOBI_SERVERS: readonly ServerOption[] = [
  { id: 'Server1', name: 'server1' },
  { id: 'Server2', name: 'server2' },
  { id: 'Server3', name: 'server3' },
  { id: 'Server4', name: 'server4' },
  { id: 'Server5', name: 'server5' },
  { id: 'Server6', name: 'server6' },
  { id: 'Server7', name: 'server7' },
  { id: 'Server8910', name: 'server8910' },
  { id: 'Server11', name: 'server11' },
  { id: 'Server12', name: 'server12' },
  { id: 'Server13', name: 'server13' },
  { id: 'Server14', name: 'server14' },
  { id: 'Super1', name: 'super1' },
  { id: 'Super2', name: 'super2' },
  { id: 'Super3', name: 'super3' },
  { id: 'Universe1', name: 'universe1' },
  { id: 'Naga', name: 'naga' },
]

export function getPublicUrl(path: string): string {
  const base = import.meta.env.BASE_URL.endsWith('/')
    ? import.meta.env.BASE_URL
    : `${import.meta.env.BASE_URL}/`
  return `${base}${path.replace(/^\/+/, '')}`
}

export function getTeaMobiUrl(path: string): string {
  return getPublicUrl(`TeaMobi/${path.replace(/^\/+/, '')}`)
}

export function getDefaultServerId(locale: string): string {
  return locale === 'vi' ? 'Server1' : 'Universe1'
}

export function resolveServerId(
  servers: readonly ServerOption[],
  defaultServerId: string,
  serverFromUrl?: string | null,
): string {
  if (serverFromUrl && servers.some((server) => server.id === serverFromUrl)) {
    return serverFromUrl
  }
  if (defaultServerId && servers.some((server) => server.id === defaultServerId)) {
    return defaultServerId
  }
  return servers[0]?.id ?? ''
}

export function replaceVietnameseChars(str: string): string {
  return str
    .normalize('NFD')
    .replace(/[\u0300-\u036f]/g, '')
    .replace(/đ/g, 'd')
    .replace(/Đ/g, 'D')
}

export function normalizeSearchText(str: string): string {
  return replaceVietnameseChars(str).toLowerCase()
}

export function matchesSearchQuery(
  query: string,
  ...fields: Array<string | number | null | undefined>
): boolean {
  const normalizedQuery = normalizeSearchText(query)
  if (!normalizedQuery) {
    return true
  }
  const haystack = normalizeSearchText(fields.map((field) => field ?? '').join('|'))
  return haystack.includes(normalizedQuery)
}

export function sortByField<T extends { id: number; name?: string; icon?: number }>(
  items: readonly T[],
  sortBy: SortBy,
  reversed: boolean,
): T[] {
  const sorted = [...items]
  switch (sortBy) {
    case 'id':
      sorted.sort((a, b) => a.id - b.id)
      break
    case 'name':
      sorted.sort((a, b) => (a.name ?? '').localeCompare(b.name ?? ''))
      break
    case 'icon':
      sorted.sort((a, b) => (a.icon ?? 0) - (b.icon ?? 0))
      break
  }
  if (reversed) {
    sorted.reverse()
  }
  return sorted
}

export function slicePage<T>(items: readonly T[], count: number): T[] {
  return items.slice(0, count)
}

export async function copyToClipboard(content: string | number): Promise<boolean> {
  try {
    await navigator.clipboard.writeText(String(content))
    return true
  } catch (err) {
    console.error('Failed to copy to clipboard', err)
    return false
  }
}

function roundTo2(value: number): number {
  return Math.round(value * 100) / 100
}

export function formatCompactNumber(value: number): string {
  if (value < 1000) {
    return value.toString()
  }
  if (value < 1_000_000) {
    return `${roundTo2(value / 1000)}K`
  }
  if (value < 1_000_000_000) {
    return `${roundTo2(value / 1_000_000)}M`
  }
  return `${roundTo2(value / 1_000_000_000)}B`
}

export function formatDuration(ms: number): string {
  if (ms < 1000) {
    return `${ms}ms`
  }
  if (ms < 60_000) {
    return `${roundTo2(ms / 1000)}s`
  }
  if (ms < 3_600_000) {
    return `${roundTo2(ms / 60_000)}m`
  }
  return `${roundTo2(ms / 3_600_000)}h`
}

export function formatLastUpdated(rawDate: string, locale?: string): string {
  const trimmed = rawDate.trim()
  if (!trimmed) {
    return ''
  }
  const date = new Date(trimmed)
  if (Number.isNaN(date.getTime())) {
    return trimmed
  }
  const formattedDate = locale ? date.toLocaleString(locale) : date.toLocaleString()
  const relative = locale ? moment(date).locale(locale).fromNow() : moment(date).fromNow()
  return `${formattedDate} (${relative})`
}

export async function fetchJson<T>(url: string, signal?: AbortSignal): Promise<T> {
  const response = await fetch(url, { signal })
  if (!response.ok) {
    throw new Error(`Failed to fetch ${url}: ${response.status} ${response.statusText}`)
  }
  return (await response.json()) as T
}

export async function fetchText(url: string, signal?: AbortSignal): Promise<string> {
  const response = await fetch(url, { signal })
  if (!response.ok) {
    throw new Error(`Failed to fetch ${url}: ${response.status} ${response.statusText}`)
  }
  return await response.text()
}

export async function fetchTeaMobiData<T>(
  serverId: string,
  jsonFileName: string,
  signal?: AbortSignal,
): Promise<{ data: T; lastUpdatedRaw: string }> {
  const [data, lastUpdatedRaw] = await Promise.all([
    fetchJson<T>(getTeaMobiUrl(`${serverId}/${jsonFileName}`), signal),
    fetchText(getTeaMobiUrl(`${serverId}/LastUpdated`), signal),
  ])
  return { data, lastUpdatedRaw }
}

export function updateHashParams(updates: Record<string, string | undefined>): void {
  const { page, params } = parseHashRoute()
  for (const [key, value] of Object.entries(updates)) {
    if (value === undefined || value === '') {
      params.delete(key)
    } else {
      params.set(key, value)
    }
  }
  currentServerParam.value = params.get('server') ?? undefined
  const nextHash = buildHashRoute(page, params)
  window.history.replaceState(null, '', nextHash)
}

let smallImgPromise: Promise<SmallImgEntry[]> | null = null
const bigIconImageCache = new Map<number, Promise<HTMLImageElement | null>>()
const iconUrlCache = new Map<number, Promise<string>>()

function loadSmallImg(): Promise<SmallImgEntry[]> {
  if (!smallImgPromise) {
    smallImgPromise = fetchJson<SmallImgEntry[]>(getTeaMobiUrl('SmallImg.json')).catch(() => [])
  }
  return smallImgPromise
}

function loadBigIconImage(bigIndex: number): Promise<HTMLImageElement | null> {
  const cached = bigIconImageCache.get(bigIndex)
  if (cached) {
    return cached
  }
  const promise = new Promise<HTMLImageElement | null>((resolve) => {
    const img = new Image()
    img.onload = () => resolve(img)
    img.onerror = () => resolve(null)
    img.src = getTeaMobiUrl(`BigIcons/Big${bigIndex}.png`)
  })
  bigIconImageCache.set(bigIndex, promise)
  return promise
}

async function createIconUrl(iconId: number): Promise<string> {
  const fallbackUrl = getTeaMobiUrl(`Icons/${iconId}.png`)
  if (iconId < 0) {
    return fallbackUrl
  }

  const smallImg = await loadSmallImg()
  const entry = smallImg[iconId]
  if (!entry) {
    return fallbackUrl
  }

  const [bigIndex, x, y, width, height] = entry
  if (
    bigIndex < 0 ||
    x < 0 ||
    y < 0 ||
    x >= 256 ||
    y >= 256 ||
    width <= 0 ||
    height <= 0 ||
    width >= 256 ||
    height >= 256
  ) {
    return fallbackUrl
  }

  const bigImg = await loadBigIconImage(bigIndex)
  if (!bigImg || bigImg.naturalWidth === 0 || bigImg.naturalHeight === 0) {
    return fallbackUrl
  }

  const zoom = Math.round(bigImg.naturalWidth / 255) || 4
  const sx = x * zoom
  const sy = y * zoom
  const sw = width * zoom
  const sh = height * zoom

  if (sx + sw > bigImg.naturalWidth || sy + sh > bigImg.naturalHeight) {
    return fallbackUrl
  }

  const canvas = document.createElement('canvas')
  canvas.width = sw
  canvas.height = sh
  const ctx = canvas.getContext('2d')
  if (!ctx) {
    return fallbackUrl
  }

  ctx.drawImage(bigImg, sx, sy, sw, sh, 0, 0, sw, sh)
  return canvas.toDataURL()
}

export function resolveIconUrl(iconId: number): Promise<string> {
  const cached = iconUrlCache.get(iconId)
  if (cached) {
    return cached
  }
  const promise = createIconUrl(iconId)
  iconUrlCache.set(iconId, promise)
  return promise
}

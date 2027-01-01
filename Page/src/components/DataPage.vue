<script setup lang="ts" generic="Raw, T extends DataEntry">
import { computed, onMounted, onUnmounted, ref, shallowRef, watch } from 'vue'
import { useI18n } from 'vue-i18n'
import type { DataEntry, ServerOption, SortBy } from '../types/data'
import {
  DEFAULT_PAGE_SIZE,
  TEAMOBI_SERVERS,
  fetchTeaMobiData,
  formatLastUpdated,
  getDefaultServerId,
  matchesSearchQuery,
  resolveServerId,
  slicePage,
  sortByField,
  updateHashParams,
} from '../utils/common'
import { parseHashRoute } from '../utils/hashRoute'
import { PLANET_LABEL_KEYS, type Planet } from '../utils/planet'
import LoadMore from './LoadMore.vue'
import LoadingPage from './LoadingPage.vue'
import PageHeader from './PageHeader.vue'

const props = withDefaults(
  defineProps<{
    title: string
    placeholder: string
    jsonFileName: string
    /** Turn the parsed JSON file into the list of entries to show. */
    transform: (raw: Raw, serverId: string) => T[]
    searchFields: (entry: T) => Array<string | number>
    /** Planet groups offered as a filter. Leave empty to hide the filter. */
    planets?: readonly Planet[]
    planetOf?: (entry: T) => Planet
    includeIcon?: boolean
    pageSize?: number
    servers?: readonly ServerOption[]
    defaultServerId?: string
  }>(),
  {
    planets: () => [],
    planetOf: undefined,
    includeIcon: true,
    pageSize: DEFAULT_PAGE_SIZE,
    servers: () => TEAMOBI_SERVERS,
    defaultServerId: '',
  },
)

defineSlots<{ default(props: { entries: T[] }): unknown }>()

const { t, locale } = useI18n()

/** Keep the loading picture on screen long enough to be seen. */
const MIN_LOADING_MS = 1000

const ownPage = parseHashRoute().page

const resolvedDefaultServerId = computed(
  () => props.defaultServerId || getDefaultServerId(locale.value),
)

const entries = shallowRef<T[]>([])
const lastUpdatedRaw = ref('')
const loading = ref(true)
const hasError = ref(false)
const visibleCount = ref(props.pageSize)

const selectedServerId = ref('')
const searchQuery = ref('')
const sortBy = ref<SortBy>('id')
const reversed = ref(false)
const planet = ref<Planet | ''>('')

function readRoute() {
  const { page, params } = parseHashRoute()
  if (page !== ownPage) {
    return
  }
  const sort = params.get('sort')
  selectedServerId.value = resolveServerId(
    props.servers,
    resolvedDefaultServerId.value,
    params.get('server'),
  )
  searchQuery.value = params.get('q') ?? ''
  sortBy.value = sort === 'name' || (sort === 'icon' && props.includeIcon) ? sort : 'id'
  reversed.value = params.get('inverse') === 'true'
  planet.value = props.planets.find((option) => option === params.get('planet')) ?? ''
}

// Browsers limit how often the URL may be rewritten, so wait for typing to pause.
let routeTimer: ReturnType<typeof setTimeout> | undefined

function writeRoute() {
  updateHashParams({
    server:
      selectedServerId.value === resolvedDefaultServerId.value ? undefined : selectedServerId.value,
    q: searchQuery.value,
    sort: sortBy.value === 'id' ? undefined : sortBy.value,
    inverse: reversed.value ? 'true' : undefined,
    planet: planet.value,
  })
}

readRoute()
writeRoute()

watch([selectedServerId, searchQuery, sortBy, reversed, planet], () => {
  visibleCount.value = props.pageSize
  clearTimeout(routeTimer)
  routeTimer = setTimeout(writeRoute, 300)
})

const filteredEntries = computed(() => {
  const { planetOf, searchFields } = props
  const matched = entries.value.filter(
    (entry) =>
      (!planet.value || planetOf?.(entry) === planet.value) &&
      matchesSearchQuery(searchQuery.value.trim(), ...searchFields(entry)),
  )
  return sortByField(matched, sortBy.value, reversed.value)
})

const visibleEntries = computed(() => slicePage(filteredEntries.value, visibleCount.value))

const lastUpdated = computed(() => formatLastUpdated(lastUpdatedRaw.value, locale.value))

let activeAbortController: AbortController | null = null

async function load() {
  activeAbortController?.abort()
  const controller = new AbortController()
  activeAbortController = controller

  loading.value = true
  hasError.value = false
  const minLoadingTime = new Promise((resolve) => setTimeout(resolve, MIN_LOADING_MS))

  try {
    const { data, lastUpdatedRaw: rawDate } = await fetchTeaMobiData<Raw>(
      selectedServerId.value,
      props.jsonFileName,
      controller.signal,
    )
    await minLoadingTime
    // The server may have been switched again during the wait.
    if (controller.signal.aborted) {
      return
    }
    entries.value = props.transform(data, selectedServerId.value)
    lastUpdatedRaw.value = rawDate
  } catch (err) {
    if (controller.signal.aborted) {
      return
    }
    console.error(`Failed to load ${props.jsonFileName}`, err)
    entries.value = []
    lastUpdatedRaw.value = ''
    hasError.value = true
  }
  loading.value = false
}

watch(selectedServerId, load, { immediate: true })

function clearFilters() {
  searchQuery.value = ''
  planet.value = ''
}

onMounted(() => window.addEventListener('hashchange', readRoute))

onUnmounted(() => {
  window.removeEventListener('hashchange', readRoute)
  clearTimeout(routeTimer)
  activeAbortController?.abort()
})
</script>

<template>
  <section>
    <PageHeader
      v-show="!loading"
      v-model:selected-server-id="selectedServerId"
      v-model:search-query="searchQuery"
      v-model:sort-by="sortBy"
      v-model:reversed="reversed"
      :title="title"
      :servers="servers"
      :json-file-name="jsonFileName"
      :placeholder="placeholder"
      :last-updated="lastUpdated"
      :include-icon="includeIcon"
    >
      <fieldset v-if="planets.length" class="ba-segment planets">
        <legend class="visually-hidden">{{ t('filterPlanet') }}</legend>
        <label>
          <input v-model="planet" type="radio" name="planet" value="" />
          <span>{{ t('all') }}</span>
        </label>
        <label v-for="option in planets" :key="option">
          <input v-model="planet" type="radio" name="planet" :value="option" />
          <span>{{ t(PLANET_LABEL_KEYS[option]) }}</span>
        </label>
      </fieldset>
      <output v-if="!hasError" class="count">
        {{ t('resultCount', { shown: filteredEntries.length, total: entries.length }) }}
      </output>
    </PageHeader>

    <LoadingPage v-if="loading" />
    <div v-else-if="hasError" class="ba-panel notice" role="alert">
      <p class="error">{{ t('loadError') }}</p>
      <button type="button" class="ba-button" @click="load">{{ t('retry') }}</button>
    </div>
    <div v-else-if="!filteredEntries.length" class="ba-panel notice">
      <p>{{ t('noResults') }}</p>
      <button type="button" class="ba-button ba-button--pale" @click="clearFilters">
        {{ t('clearFilters') }}
      </button>
    </div>
    <template v-else>
      <slot :entries="visibleEntries" />
      <LoadMore
        v-if="visibleEntries.length < filteredEntries.length"
        @load-more="visibleCount += pageSize"
        @load-all="visibleCount = filteredEntries.length"
      />
    </template>
  </section>
</template>

<style scoped>
.planets {
  flex: 0 1 auto;
  min-width: 0;
  overflow-x: auto;
  scrollbar-width: none;
}

.count {
  margin-left: auto;
  color: var(--ba-muted);
  font-size: 0.875rem;
  font-variant-numeric: tabular-nums;
  white-space: nowrap;
}

.notice {
  padding: 2rem 1rem;
  text-align: center;
}

.notice p {
  margin: 0 0 1rem;
}

.error {
  color: var(--ba-error);
  font-weight: 700;
}
</style>

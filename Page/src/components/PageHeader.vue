<script setup lang="ts">
import { useI18n } from 'vue-i18n'
import type { ServerOption, SortBy } from '../types/data'
import { getTeaMobiUrl } from '../utils/common'
import SearchBar from './SearchBar.vue'
import SelectServer from './SelectServer.vue'
import SortControl from './SortControl.vue'

defineProps<{
  title: string
  servers: readonly ServerOption[]
  jsonFileName: string
  placeholder: string
  lastUpdated: string
  includeIcon: boolean
}>()

const selectedServerId = defineModel<string>('selectedServerId', { required: true })
const searchQuery = defineModel<string>('searchQuery', { required: true })
const sortBy = defineModel<SortBy>('sortBy', { required: true })
const reversed = defineModel<boolean>('reversed', { required: true })

const { t } = useI18n()
</script>

<template>
  <div class="ba-panel page-header">
    <div class="title">
      <h1>{{ title }}</h1>
      <p v-if="lastUpdated">{{ t('lastUpdated') }}: {{ lastUpdated }}</p>
      <a
        class="ba-button ba-button--pale ba-button--icon raw"
        :title="t('viewRaw')"
        :aria-label="t('viewRaw')"
        :href="getTeaMobiUrl(`${selectedServerId}/${jsonFileName}`)"
        target="_blank"
        rel="noopener"
      >
        <span class="material-icons-round" aria-hidden="true">data_object</span>
      </a>
    </div>
    <div class="controls">
      <SelectServer v-model="selectedServerId" class="server" :servers="servers" />
      <SearchBar v-model="searchQuery" class="search" :placeholder="placeholder" />
      <SortControl
        v-model:sort-by="sortBy"
        v-model:reversed="reversed"
        class="sort"
        :include-icon="includeIcon"
      />
    </div>
    <div class="filters"><slot /></div>
  </div>
</template>

<style scoped>
.page-header {
  margin-bottom: 20px;
  padding: 16px 20px;
  position: relative;
  isolation: isolate;
}

.page-header::before {
  content: '';
  position: absolute;
  inset: 0 auto 0 0;
  z-index: -1;
  width: min(420px, 100%);
  border-radius: inherit;
  background: url('../assets/ba/top-menu-deco.png') left top / 420px auto no-repeat;
  mask: linear-gradient(135deg, #000 20%, transparent 65%);
}

[data-theme='dark'] .page-header::before {
  display: none;
}

.title {
  display: flex;
  flex-wrap: wrap;
  align-items: center;
  gap: 4px 28px;
  margin-bottom: 14px;
  padding-left: 12px;
}

h1 {
  position: relative;
  isolation: isolate;
  margin: 0;
  padding: 0.3rem 1.5rem;
  color: #fff;
  font-size: 1.35rem;
  line-height: 1.35;
}

h1::before {
  content: '';
  position: absolute;
  inset: 0;
  z-index: -1;
  background: var(--ba-navy);
  border-left: 5px solid var(--ba-cyan);
  transform: skewX(-20deg);
}

.title p {
  flex: 1;
  margin: 0;
  color: var(--ba-muted);
  font-size: 0.875rem;
}

.raw {
  margin-left: auto;
}

.controls {
  display: grid;
  grid-template: 'server search sort' auto / minmax(180px, 240px) 1fr auto;
  gap: 12px;
}

.server {
  grid-area: server;
}

.search {
  grid-area: search;
}

.sort {
  grid-area: sort;
}

.filters {
  display: flex;
  flex-wrap: wrap;
  align-items: center;
  gap: 8px 16px;
  margin-top: 12px;
}

@media (max-width: 700px) {
  .page-header {
    margin-bottom: 14px;
    padding: 12px;
  }

  .title {
    padding-left: 8px;
  }

  .title p {
    order: 1;
    flex-basis: 100%;
    font-size: 0.8rem;
  }

  .controls {
    grid-template: 'search search' auto 'server sort' auto / minmax(0, 1fr) auto;
    gap: 10px;
  }
}
</style>

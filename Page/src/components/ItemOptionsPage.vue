<script setup lang="ts">
import { useI18n } from 'vue-i18n'
import type { ItemOptionTemplate } from '../types/data'
import CopyId from './CopyId.vue'
import DataPage from './DataPage.vue'

const { t } = useI18n()

function toEntries(options: ItemOptionTemplate[]): ItemOptionTemplate[] {
  return options
}

/** Split a name so that each `#`, the value placeholder, can be highlighted. */
function splitName(name: string): string[] {
  return name.split(/(#)/).filter(Boolean)
}
</script>

<template>
  <DataPage
    v-slot="{ entries }"
    :title="t('itemOptions')"
    :placeholder="t('searchItemOption')"
    json-file-name="ItemOptionTemplates.json"
    :transform="toEntries"
    :search-fields="(option) => [option.name, option.id]"
    :include-icon="false"
    :page-size="60"
  >
    <p class="hint"><mark>#</mark> {{ t('itemOptionHint') }}</p>
    <ul class="options">
      <li v-for="option in entries" :key="option.id" class="ba-row option">
        <CopyId :id="option.id" class="id" />
        <span v-if="option.name.trim()" class="name">
          <template v-for="(part, index) in splitName(option.name)" :key="index">
            <mark v-if="part === '#'">#</mark>
            <template v-else>{{ part }}</template>
          </template>
        </span>
        <span v-else class="name empty">{{ t('noName') }}</span>
        <span class="type">{{ t('type') }} {{ option.type }}</span>
      </li>
    </ul>
  </DataPage>
</template>

<style scoped>
.hint {
  width: fit-content;
  margin: 0 0 12px;
  padding: 4px 12px;
  border-radius: 4px;
  background: var(--ba-paper);
  font-size: 0.875rem;
  transform: skewX(-10deg);
}

.options {
  display: grid;
  grid-template-columns: repeat(auto-fill, minmax(min(100%, 400px), 1fr));
  gap: 10px 14px;
  margin: 0;
  padding: 0;
  list-style: none;
}

.option {
  display: flex;
  align-items: center;
  gap: 12px;
  min-height: 52px;
  padding: 8px 12px;
}

.id {
  justify-content: space-between;
  min-width: 76px;
}

.name {
  flex: 1;
  min-width: 0;
  font-weight: 700;
  line-height: 1.4;
  overflow-wrap: anywhere;
}

.empty {
  color: var(--ba-muted);
  font-weight: 400;
}

mark {
  padding: 0 4px;
  border-radius: 3px;
  background: var(--ba-yellow);
  color: var(--ba-on-bright);
  font-weight: 700;
}

.type {
  flex: none;
  color: var(--ba-muted);
  font-size: 0.8rem;
}
</style>

<script setup lang="ts">
import { useI18n } from 'vue-i18n'
import type { ItemTemplate } from '../types/data'
import { getItemPlanet, type Planet } from '../utils/planet'
import DataPage from './DataPage.vue'
import ItemCard from './ItemCard.vue'

interface ItemEntry extends ItemTemplate {
  isNew: boolean
}

const NEW_ITEM_COUNT = 49
const PLANETS: readonly Planet[] = ['earth', 'namek', 'saiyan', 'common']

const { t } = useI18n()

function toEntries(items: ItemTemplate[]): ItemEntry[] {
  return items.map((item, index) => ({ ...item, isNew: index >= items.length - NEW_ITEM_COUNT }))
}
</script>

<template>
  <DataPage
    v-slot="{ entries }"
    :title="t('items')"
    :placeholder="t('searchItem')"
    json-file-name="ItemTemplates.json"
    :transform="toEntries"
    :search-fields="(item) => [item.name, item.description, item.id]"
    :planets="PLANETS"
    :planet-of="(item) => getItemPlanet(item.gender)"
  >
    <div class="items">
      <ItemCard v-for="item in entries" :key="item.id" :item="item" :is-new="item.isNew" />
    </div>
  </DataPage>
</template>

<style scoped>
.items {
  display: grid;
  grid-template-columns: repeat(auto-fill, minmax(min(100%, 330px), 1fr));
  gap: 14px;
}
</style>

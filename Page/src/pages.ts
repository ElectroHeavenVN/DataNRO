import type { Component } from 'vue'
import ItemOptionsPage from './components/ItemOptionsPage.vue'
import ItemsPage from './components/ItemsPage.vue'
import MapsPage from './components/MapsPage.vue'
import MonstersPage from './components/MonstersPage.vue'
import NpcsPage from './components/NpcsPage.vue'
import SkillsPage from './components/SkillsPage.vue'

export type PageId = 'items' | 'skills' | 'itemOptions' | 'npcs' | 'mobs' | 'maps'

export interface PageInfo {
  id: PageId
  labelKey: string
  component: Component
  /** Short description on the home page. Pages without one are not ready yet. */
  descriptionKey?: string
}

export const PAGES: readonly PageInfo[] = [
  { id: 'items', labelKey: 'items', component: ItemsPage, descriptionKey: 'homeItems' },
  { id: 'skills', labelKey: 'skills', component: SkillsPage, descriptionKey: 'homeSkills' },
  {
    id: 'itemOptions',
    labelKey: 'itemOptions',
    component: ItemOptionsPage,
    descriptionKey: 'homeItemOptions',
  },
  { id: 'npcs', labelKey: 'npcs', component: NpcsPage },
  { id: 'mobs', labelKey: 'monsters', component: MonstersPage, descriptionKey: 'homeMonsters' },
  { id: 'maps', labelKey: 'maps', component: MapsPage, descriptionKey: 'homeMaps' },
]

<script setup lang="ts">
import { useI18n } from 'vue-i18n'
import type { NClass, SkillTemplate } from '../types/data'
import { getSkillPlanet, type Planet } from '../utils/planet'
import DataPage from './DataPage.vue'
import SkillCard from './SkillCard.vue'

interface SkillEntry extends SkillTemplate {
  planet: Planet
}

const PLANETS: readonly Planet[] = ['earth', 'namek', 'saiyan', 'common', 'monkey']

const { t } = useI18n()

/** Merge skills that are repeated in several classes into a single entry. */
function toEntries(classes: NClass[]): SkillEntry[] {
  const merged = new Map<number, { template: SkillTemplate; classIds: number[] }>()
  for (const { classId, skillTemplates } of classes) {
    for (const template of skillTemplates) {
      const existing = merged.get(template.id)
      if (existing) {
        existing.classIds.push(classId)
      } else {
        merged.set(template.id, { template, classIds: [classId] })
      }
    }
  }
  return [...merged.values()].map(({ template, classIds }) => ({
    ...template,
    planet: getSkillPlanet(classIds),
  }))
}
</script>

<template>
  <DataPage
    v-slot="{ entries }"
    :title="t('skills')"
    :placeholder="t('searchSkill')"
    json-file-name="NClasses.json"
    :transform="toEntries"
    :search-fields="(skill) => [skill.name, skill.description, skill.damInfo, skill.id]"
    :planets="PLANETS"
    :planet-of="(skill) => skill.planet"
  >
    <div class="skills">
      <SkillCard v-for="skill in entries" :key="skill.id" :skill="skill" :planet="skill.planet" />
    </div>
  </DataPage>
</template>

<style scoped>
.skills {
  display: grid;
  grid-template-columns: repeat(auto-fill, minmax(min(100%, 380px), 1fr));
  gap: 14px;
}
</style>

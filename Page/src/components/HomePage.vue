<script setup lang="ts">
import { useI18n } from 'vue-i18n'
import { PAGES } from '../pages'
import { buildHashRoute } from '../utils/hashRoute'
import NavIcon from './NavIcon.vue'

const { t } = useI18n()

const readyPages = PAGES.filter((page) => page.descriptionKey)
const pendingPages = PAGES.filter((page) => !page.descriptionKey)
</script>

<template>
  <div class="home">
    <h1 class="ba-panel">{{ t('plsSelectAPage') }}</h1>
    <a v-for="page in readyPages" :key="page.id" class="card" :href="buildHashRoute(page.id)">
      <NavIcon :name="page.id" />
      <span>
        <strong>{{ t(page.labelKey) }}</strong>
        <small v-if="page.descriptionKey">{{ t(page.descriptionKey) }}</small>
      </span>
    </a>
    <p class="ba-panel">
      {{ t('comingSoon') }}: {{ pendingPages.map((page) => t(page.labelKey)).join(', ') }}
    </p>
  </div>
</template>

<style scoped>
.home {
  display: grid;
  gap: 20px;
  max-width: 620px;
  margin: clamp(0px, 6vh, 60px) auto 0;
}

h1,
p {
  justify-self: center;
  margin: 0;
  padding: 6px 18px;
  font-size: 1rem;
  text-align: center;
}

p {
  color: var(--ba-muted);
  font-size: 0.875rem;
}

.card {
  --angle: -20deg;
  position: relative;
  isolation: isolate;
  display: flex;
  align-items: center;
  gap: 18px;
  min-height: 96px;
  margin: 0 18px;
  padding: 14px 36px;
  color: var(--ba-ink);
  text-decoration: none;
  transition: transform var(--ba-press);
}

.card::before,
.card::after {
  content: '';
  position: absolute;
  inset: 0;
  z-index: -1;
  border-radius: 6px;
  transform: skewX(var(--angle));
}

.card::before {
  background: var(--ba-paper) url('../assets/ba/card-deco.png') right center / auto 100% no-repeat;
  box-shadow: 0 3px 4px var(--ba-shadow);
}

.card::after {
  border-left: 8px solid var(--ba-cyan);
  background: url('../assets/ba/card-foot.svg') left bottom / 56px 40px no-repeat;
}

[data-theme='dark'] .card::before {
  background-image: none;
}

[data-theme='dark'] .card::after {
  background-image: none;
}

.card:hover {
  transform: translateY(-3px);
}

.card:active {
  transform: scale(0.97);
}

.card svg {
  flex: none;
  width: 54px;
  height: 54px;
}

strong,
small {
  display: block;
}

strong {
  font-size: 1.3rem;
  line-height: 1.3;
}

small {
  color: var(--ba-muted);
  font-size: 0.9rem;
}
</style>

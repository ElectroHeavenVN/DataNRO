<script setup lang="ts">
import { useI18n } from 'vue-i18n'
import { PAGES } from '../pages'
import { buildHashRoute, currentServerParam } from '../utils/hashRoute'
import NavIcon from './NavIcon.vue'

defineProps<{
  currentPage: string
}>()

const { t } = useI18n()
</script>

<template>
  <nav class="app-nav" :aria-label="t('navLabel')">
    <a
      v-for="page in PAGES"
      :key="page.id"
      :class="{ pending: !page.descriptionKey }"
      :href="buildHashRoute(page.id, { server: currentServerParam })"
      :aria-current="currentPage === page.id ? 'page' : undefined"
    >
      <NavIcon :name="page.id" />
      <span>{{ t(page.labelKey) }}</span>
    </a>
  </nav>
</template>

<style scoped>
.app-nav {
  position: fixed;
  inset: auto 0 0;
  z-index: 100;
  display: flex;
  justify-content: center;
  height: calc(var(--ba-nav-height) + env(safe-area-inset-bottom));
  padding: 0 max(4px, env(safe-area-inset-right)) env(safe-area-inset-bottom)
    max(4px, env(safe-area-inset-left));
  background: var(--ba-nav);
  border-top: 2px solid var(--ba-cyan);
  box-shadow: 0 -6px 20px var(--ba-shadow);
  user-select: none;
}

a {
  position: relative;
  isolation: isolate;
  display: flex;
  flex: 1 1 0;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  gap: 2px;
  min-width: 0;
  max-width: 132px;
  color: var(--ba-ink);
  font-size: clamp(0.62rem, 2.9vw, 0.85rem);
  font-weight: 700;
  line-height: 1.15;
  text-align: center;
  text-decoration: none;
  -webkit-tap-highlight-color: transparent;
}

a:focus-visible {
  outline-offset: -3px;
}

svg {
  flex: none;
  width: 32px;
  height: 32px;
  transition: transform var(--ba-press);
}

a:hover svg,
a[aria-current] svg {
  transform: translateY(-2px) scale(1.06);
}

a:active svg {
  transform: scale(0.95);
}

a[aria-current]::before {
  content: '';
  position: absolute;
  inset: 0 4px;
  z-index: -1;
  background: linear-gradient(#72daff73, #72daff1f);
  transform: skewX(-10deg);
}

a[aria-current]::after {
  content: '';
  position: absolute;
  bottom: 2px;
  width: 30px;
  height: 3px;
  border-radius: 2px;
  background: var(--ba-yellow);
}

.pending:not([aria-current]) svg {
  opacity: 0.5;
}
</style>

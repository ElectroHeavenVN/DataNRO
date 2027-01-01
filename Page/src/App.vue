<script setup lang="ts">
import { computed, onMounted, onUnmounted, ref } from 'vue'
import { useI18n } from 'vue-i18n'
import logoDark from './assets/ba/logo-dark.png'
import logoLight from './assets/ba/logo-light.png'
import gbFlag from './assets/flags/gb.svg'
import vnFlag from './assets/flags/vn.svg'
import AppNav from './components/AppNav.vue'
import HomePage from './components/HomePage.vue'
import NotFound from './components/NotFound.vue'
import { setLocale, type AppLocale } from './i18n'
import { PAGES } from './pages'
import { currentServerParam, parseHashRoute } from './utils/hashRoute'

const { t, locale } = useI18n()

const discordEmbedShown = ref(false)
const theme = ref(getPreferredTheme())

function toggleLocale() {
  const nextLocale: AppLocale = locale.value === 'vi' ? 'en' : 'vi'
  setLocale(nextLocale)
}

function getPreferredTheme(): 'light' | 'dark' {
  const savedTheme = localStorage.getItem('theme')
  if (savedTheme === 'light' || savedTheme === 'dark') {
    return savedTheme
  }
  return window.matchMedia('(prefers-color-scheme: dark)').matches ? 'dark' : 'light'
}

function toggleTheme() {
  theme.value = theme.value === 'light' ? 'dark' : 'light'
  document.documentElement.setAttribute('data-theme', theme.value)
  localStorage.setItem('theme', theme.value)
}

document.documentElement.setAttribute('data-theme', theme.value)

const currentPage = ref(parseHashRoute().page)
const activePage = computed(() => PAGES.find((page) => page.id === currentPage.value))

function syncCurrentPage() {
  const { page, params } = parseHashRoute()
  if (page !== currentPage.value) {
    window.scrollTo(0, 0)
  }
  currentPage.value = page
  currentServerParam.value = params.get('server') ?? undefined
}

onMounted(() => window.addEventListener('hashchange', syncCurrentPage))
onUnmounted(() => window.removeEventListener('hashchange', syncCurrentPage))
</script>

<template>
  <header>
    <a class="brand" href="#/" :aria-label="t('goBackToHomepage')">
      <img :src="theme === 'light' ? logoLight : logoDark" alt="DataNRO" width="80" height="40" />
      <span>by ElectroHeavenVN</span>
    </a>
    <div class="actions">
      <button
        type="button"
        :title="t('toggleTheme')"
        :aria-label="t('toggleTheme')"
        @click="toggleTheme"
      >
        <font-awesome-icon :icon="`fa-solid ${theme === 'light' ? 'fa-moon' : 'fa-sun'}`" />
      </button>
      <button
        type="button"
        :title="`${t('language.label')}: ${t(`language.${locale}`)}`"
        :aria-label="`${t('language.label')}: ${t(`language.${locale}`)}`"
        @click="toggleLocale"
      >
        <img class="flag" :src="locale === 'vi' ? vnFlag : gbFlag" alt="" />
      </button>
      <button
        type="button"
        class="discord"
        title="Discord"
        aria-label="Discord"
        :aria-expanded="discordEmbedShown"
        @click="discordEmbedShown = !discordEmbedShown"
      >
        <font-awesome-icon icon="fa-brands fa-discord" />
      </button>
      <a
        href="https://github.com/ElectroHeavenVN/DataNRO"
        target="_blank"
        rel="noopener"
        title="GitHub"
        aria-label="GitHub"
      >
        <font-awesome-icon icon="fa-brands fa-github" />
      </a>
    </div>
  </header>

  <main>
    <HomePage v-if="!currentPage" />
    <component :is="activePage.component" v-else-if="activePage" />
    <NotFound v-else />
  </main>

  <iframe
    v-if="discordEmbedShown"
    class="discord-embed"
    title="Discord"
    src="https://discord.com/widget?id=1115634791321190420&theme=dark"
    allowtransparency="true"
    frameborder="0"
    sandbox="allow-popups allow-popups-to-escape-sandbox allow-same-origin allow-scripts"
  ></iframe>

  <AppNav :current-page="currentPage" />
</template>

<style scoped>
header {
  position: sticky;
  top: 0;
  z-index: 100;
  display: flex;
  align-items: center;
  justify-content: space-between;
  height: 60px;
  padding: 0 clamp(8px, 3vw, 32px);
  background: var(--ba-nav);
  border-bottom: 2px solid var(--ba-cyan);
  box-shadow: 0 3px 8px var(--ba-shadow);
}

.brand {
  display: flex;
  flex-direction: column;
  align-items: center;
  color: var(--ba-muted);
  font-size: 0.65rem;
  font-weight: 700;
  line-height: 1.2;
  text-decoration: none;
  user-select: none;
}

.brand img {
  display: block;
}

.actions {
  display: flex;
  flex: none;
}

.actions > * {
  display: grid;
  place-items: center;
  width: 44px;
  height: 44px;
  padding: 0;
  border: 0;
  border-radius: 4px;
  background: none;
  color: var(--ba-ink);
  font-size: 1.25rem;
  cursor: pointer;
}

.actions > *:hover {
  background: var(--ba-pale);
}

.actions .discord {
  color: #5865f2;
}

.flag {
  width: 24px;
  height: 18px;
  border-radius: 3px;
  object-fit: cover;
  box-shadow: 0 0 0 1px var(--ba-line);
}

main {
  max-width: 1320px;
  min-height: calc(100vh - 60px);
  margin: 0 auto;
  /* The page navigation is fixed to the bottom, so leave room for it. */
  padding: 20px clamp(10px, 3vw, 32px)
    calc(var(--ba-nav-height) + env(safe-area-inset-bottom) + 24px);
  overflow-x: clip;
}

.discord-embed {
  position: fixed;
  top: 70px;
  right: 10px;
  z-index: 99;
  width: min(350px, calc(100% - 20px));
  height: calc(100dvh - 70px - var(--ba-nav-height) - env(safe-area-inset-bottom) - 10px);
  border: 0;
  border-radius: 10px;
  box-shadow: 0 0 10px #00000080;
}

/* On small screens the header scrolls away to leave more room for the data. */
@media (max-width: 700px), (max-height: 500px) {
  header {
    position: relative;
  }

  main {
    padding-top: 12px;
  }
}
</style>

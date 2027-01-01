import { createApp } from 'vue'
import { library } from '@fortawesome/fontawesome-svg-core'
import { faMoon, faSun } from '@fortawesome/free-solid-svg-icons'
import { faDiscord, faGithub } from '@fortawesome/free-brands-svg-icons'
import { FontAwesomeIcon } from '@fortawesome/vue-fontawesome'
import App from './App.vue'
import i18n from './i18n'
import './assets/style.css'
import { installClickEffect } from './utils/clickEffect'

// Register only the icons in use: the full packs add over 1 MB of JavaScript.
library.add(faMoon, faSun, faDiscord, faGithub)

createApp(App).use(i18n).component('font-awesome-icon', FontAwesomeIcon).mount('#app')

installClickEffect()

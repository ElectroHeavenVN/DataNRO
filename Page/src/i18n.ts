import { createI18n } from 'vue-i18n'
import moment from 'moment'
import 'moment/dist/locale/vi'
import en from './locales/en.json'
import vi from './locales/vi.json'

export const SUPPORTED_LOCALES = ['en', 'vi'] as const
export type AppLocale = (typeof SUPPORTED_LOCALES)[number]

type MessageSchema = typeof en

const STORAGE_KEY = 'datanro-locale'

function isSupportedLocale(locale: string | undefined | null): locale is AppLocale {
  return SUPPORTED_LOCALES.includes(locale as AppLocale)
}

function getInitialLocale(): AppLocale {
  if (typeof window !== 'undefined') {
    const savedLocale = window.localStorage.getItem(STORAGE_KEY)
    if (isSupportedLocale(savedLocale)) {
      return savedLocale
    }

    const browserLocale = window.navigator.language.split('-')[0]?.toLowerCase()
    if (isSupportedLocale(browserLocale)) {
      return browserLocale
    }
  }

  return 'en'
}

const initialLocale = getInitialLocale()

moment.locale(initialLocale)

if (typeof document !== 'undefined') {
  document.documentElement.lang = initialLocale
}

const i18n = createI18n<[MessageSchema], AppLocale, false>({
  legacy: false,
  locale: initialLocale,
  fallbackLocale: 'en',
  messages: {
    en,
    vi,
  },
})

export function setLocale(locale: AppLocale): void {
  i18n.global.locale.value = locale
  moment.locale(locale)
  if (typeof window !== 'undefined') {
    window.localStorage.setItem(STORAGE_KEY, locale)
  }
  if (typeof document !== 'undefined') {
    document.documentElement.lang = locale
  }
}

export default i18n

import { onMounted, onUnmounted, readonly, ref } from 'vue'
import { updateHashParams } from './common'
import { parseHashRoute } from './hashRoute'

/** Keep the ID of the open entry in the URL, so that a link can point to it. */
export function useOpenEntry(paramName: string) {
  const openId = ref<string | null>(null)

  function readRoute() {
    openId.value = parseHashRoute().params.get(paramName)
  }

  function setOpenId(id?: number) {
    updateHashParams({ [paramName]: id?.toString() })
    readRoute()
  }

  readRoute()

  onMounted(() => window.addEventListener('hashchange', readRoute))
  onUnmounted(() => window.removeEventListener('hashchange', readRoute))

  return { openId: readonly(openId), setOpenId }
}

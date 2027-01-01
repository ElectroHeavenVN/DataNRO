import type { BAClickFX } from '../vendor/ba-click-fx/fx.js'

const HIDE_DELAY_MS = 1500

/** Size of the effect, compared to the game. */
const SCALE = 0.6

/**
 * Blue Archive click effect (ba-click-fx 1.3.9, kept unmodified in vendor/).
 * The engine loads on the first press and never runs when reduced motion is requested.
 */
export function installClickEffect(): void {
  const reducedMotion = window.matchMedia('(prefers-reduced-motion: reduce)')
  let host: HTMLElement | null = null
  let engine: Promise<BAClickFX | null> | null = null
  let activePointer: number | null = null
  let hideTimer: ReturnType<typeof setTimeout> | undefined

  async function createEngine(): Promise<BAClickFX | null> {
    try {
      const { BAClickFX } = await import('../vendor/ba-click-fx/fx.js')
      host = document.createElement('div')
      host.setAttribute('aria-hidden', 'true')
      host.style.cssText =
        'position:fixed;inset:0;z-index:2147483647;overflow:hidden;pointer-events:none'
      document.body.append(host)
      return new BAClickFX({
        target: host,
        scale: SCALE,
        inputSource: 'manual',
        outputCompositing: 'browser-overlay',
        hostCompositing: 'screen',
        hostCompositingSurface: 'dom-backdrop',
      })
    } catch (err) {
      console.error('Failed to start the click effect', err)
      host?.remove()
      host = null
      return null
    }
  }

  // The full-screen overlay is visible only during an effect, so it does not slow down scrolling.
  function show() {
    clearTimeout(hideTimer)
    if (host) host.style.visibility = 'visible'
  }

  function hideLater() {
    clearTimeout(hideTimer)
    hideTimer = setTimeout(() => {
      if (host) host.style.visibility = 'hidden'
    }, HIDE_DELAY_MS)
  }

  function toPoint(event: PointerEvent) {
    return { x: event.clientX, y: event.clientY, pointerId: event.pointerId }
  }

  async function onDown(event: PointerEvent) {
    if (event.button !== 0 || !event.isPrimary || reducedMotion.matches) return
    const point = toPoint(event)
    activePointer = point.pointerId
    engine ??= createEngine()
    const fx = await engine
    if (!fx) return
    show()
    fx.pointerDown(point)
    // The pointer may have been released while the engine was loading.
    if (activePointer !== point.pointerId) {
      fx.pointerUp(point.pointerId)
      hideLater()
    }
  }

  async function onMove(event: PointerEvent) {
    if (event.pointerId !== activePointer) return
    const point = toPoint(event)
    const fx = await engine
    if (point.pointerId === activePointer) fx?.pointerMove(point)
  }

  async function onEnd(event: PointerEvent) {
    if (event.pointerId !== activePointer) return
    activePointer = null
    const fx = await engine
    if (event.type === 'pointercancel') fx?.pointerCancel(event.pointerId)
    else fx?.pointerUp(event.pointerId)
    hideLater()
  }

  const options = { capture: true, passive: true }
  window.addEventListener('pointerdown', onDown, options)
  window.addEventListener('pointermove', onMove, options)
  window.addEventListener('pointerup', onEnd, options)
  window.addEventListener('pointercancel', onEnd, options)
}

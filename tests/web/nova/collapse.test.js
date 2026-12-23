// Overview cards collapse to their title and stay that way in this browser.
import { afterEach, describe, expect, it, vi } from 'vitest'
import { nextTick } from 'vue'
import NvCard from '../../../src_assets/common/assets/web/nova/components/NvCard.vue'
import PreviewCard from '../../../src_assets/common/assets/web/nova/pages/overview/PreviewCard.vue'
import { PREVIEW_MS, resetPreviewForTests } from '../../../src_assets/common/assets/web/nova/pages/overview/usePreview.js'
import { mountNova } from './helpers.js'

afterEach(() => {
  vi.useRealTimers()
  vi.unstubAllGlobals()
  resetPreviewForTests()
})
const slots = { default: '<p>body</p>', actions: '<a>action</a>', footer: '<i>foot</i>' }

describe('collapsible cards', () => {
  it('hides everything but the title, and remembers it', async () => {
    const w = mountNova(NvCard, { props: { title: 'Hardware', collapse: 'test.a' }, slots })
    const b = w.get('button')
    expect(b.attributes('aria-expanded')).toBe('true')
    await b.trigger('click')
    expect(b.attributes('aria-expanded')).toBe('false')
    expect(w.text()).toBe('Hardware')
    w.unmount()
    const again = mountNova(NvCard, { props: { title: 'Hardware', collapse: 'test.a' }, slots })
    expect(again.text()).toBe('Hardware')
    expect(JSON.parse(localStorage.getItem('nova.collapsed'))).toContain('test.a')
    await again.get('button').trigger('click')
    expect(again.text()).toContain('body')
    expect(JSON.parse(localStorage.getItem('nova.collapsed'))).not.toContain('test.a')
    again.unmount()
  })

  it('leaves cards without an id as they were', () => {
    const w = mountNova(NvCard, { props: { title: 'Plain' }, slots })
    expect(w.find('button').exists()).toBe(false)
    w.unmount()
  })

  it('stops capturing the desktop while the preview is collapsed', async () => {
    vi.useFakeTimers()
    vi.stubGlobal('IntersectionObserver', undefined)
    vi.stubGlobal('fetch', vi.fn(async () => new Response('{}', { status: 503 })))
    const w = mountNova(PreviewCard, { props: { displays: [{ name: 'a', kind: 'output' }] } })
    await vi.advanceTimersByTimeAsync(10)
    expect(fetch).toHaveBeenCalledTimes(1)
    const title = w.get('.nv-card__toggle')
    await title.trigger('click')
    await nextTick()
    await vi.advanceTimersByTimeAsync(PREVIEW_MS * 3)
    expect(fetch).toHaveBeenCalledTimes(1)
    await title.trigger('click')
    await vi.advanceTimersByTimeAsync(10)
    expect(fetch).toHaveBeenCalledTimes(2)
    w.unmount()
  })
})

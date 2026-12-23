/**
 * @file Which cards are collapsed, remembered in this browser.
 */
import { computed, ref } from 'vue'

const KEY = 'nova.collapsed'

function load() {
  try {
    const list = JSON.parse(globalThis.localStorage?.getItem(KEY) || '[]')
    return Array.isArray(list) ? list : []
  } catch {
    return []
  }
}

const collapsed = ref(load())

/**
 * @param {() => string} id Card id; empty for a card that can't collapse.
 * @returns {{ isCollapsed: import('vue').ComputedRef<boolean>, toggle: () => void }}
 */
export function useCollapsed(id) {
  const isCollapsed = computed(() => Boolean(id()) && collapsed.value.includes(id()))
  function toggle() {
    collapsed.value = isCollapsed.value ? collapsed.value.filter((c) => c !== id()) : [...collapsed.value, id()]
    try {
      globalThis.localStorage?.setItem(KEY, JSON.stringify(collapsed.value))
    } catch { /* private window: lasts until the page is closed */ }
  }
  return { isCollapsed, toggle }
}

<script setup>
/**
 * Pair a device page (A+C design): the PIN card next to "How it works". Pairing requests are
 * polled every 2 seconds while the page is visible.
 */
import { onMounted, shallowRef } from 'vue'
import { useI18n } from 'vue-i18n'
import NvPage from './nova/components/NvPage.vue'
import PairSteps from './nova/pair/PairSteps.vue'
import PairForm from './nova/pair/PairForm.vue'
import { getConfig, getHostInfo } from './nova/api'
import { usePendingPairings } from './nova/devices/usePendingPairings'

const { t } = useI18n()
const hostName = shallowRef('')
const addresses = shallowRef([])
const { requests, loaded, failed, refresh } = usePendingPairings({ interval: 2000 })

onMounted(async () => {
  const [config, info] = await Promise.all([getConfig().catch(() => ({})), getHostInfo()])
  hostName.value = config.sunshine_name || info.name || ''
  addresses.value = info.addresses || []
})
</script>

<template>
  <NvPage :title="t('nova.pair.title')">
    <div class="nv-pair">
      <PairForm :requests="requests" :loaded="loaded" :failed="failed" :host-name="hostName"
                @changed="refresh" @retry="refresh" />
      <PairSteps :host-name="hostName" :addresses="addresses" />
    </div>
  </NvPage>
</template>

<style scoped>
@layer components {
  .nv-pair {
    display: grid;
    grid-template-columns: minmax(0, 536px) minmax(0, 320px);
    gap: var(--nv-space-6);
    align-items: start;
    justify-content: center;
    padding-top: var(--nv-space-4);
  }

  @media (max-width: 1023px) {
    .nv-pair {
      grid-template-columns: minmax(0, 1fr);
      justify-content: stretch;
      padding-top: 0;
    }
  }
}
</style>

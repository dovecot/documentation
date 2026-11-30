import { onMounted } from 'vue'
import { createMermaidRenderer } from 'vitepress-mermaid-renderer'

let initialized = false

export function useMermaid() {
	onMounted(() => {
		if (!initialized) {
			const renderer = createMermaidRenderer({
				theme: 'neutral',
			})
			renderer.setToolbar({
				showLanguageLabel: true,
				downloadFormat: 'png',
				desktop: {
					positions: { vertical: 'bottom', horizontal: 'right' },
				}
			})
			initialized = true
		} else {
			document.dispatchEvent(new Event('vitepress:routeChanged'))
		}
	})
}

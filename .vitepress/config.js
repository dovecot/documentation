import gitCommitInfo from 'git-commit-info'
import { defineConfig } from 'vitepress'
import { pagefindPlugin } from 'vitepress-plugin-pagefind'
import { generateSidebar } from 'vitepress-sidebar'
import { dovecotMdExtend } from '../lib/markdown.js'
import { getExcludes, lib_dirname } from '../lib/utility.js'
import dovecotVitepressInit from '../lib/dovecot_vitepress_init.js'
import { dovecotVitepressLlmPlugin } from '../lib/vitepress_llm.js'
import { dovecotIncludeWildcardPlugin } from '../lib/include_wildcard.js'
import { fileURLToPath, URL } from 'node:url'
import path from 'path'
import fs from 'fs'

const base = '2.4'
const base_url = 'https://doc.dovecot.org'
const hostname = `${base_url}/${base}`

export const dovecotConfig = {
	base_url: base_url,
	data_paths: {
		doveadm: '../data/doveadm.js',
		event_categories: '../data/event_categories.js',
		event_reasons: '../data/event_reasons.js',
		events: '../data/events.js',
		links_overrides: '../data/links_overrides.js',
		lua: '../data/lua.js',
		settings: '../data/settings.js',
		updates: '../data/updates.js',
	},
	gitrev: {
		align: 'right',
		hash: gitCommitInfo().shortHash,
	},
	man_includes: [
		'docs/core/man/include/*.inc'
	],
	man_paths: [
		'docs/core/man/*.[[:digit:]].md'
	],
	plugin_paths: [
		'docs/core/plugins/*.md'
	],
	url_rewrite: false,
	watch_paths: [
		'docs/**/*.md',
		'docs/**/*.inc',
		'data/**/*'
	]
}

const excludes = [
	// Exclude anything that is not in docs
	'!(docs)/**/*.md',
	// Exclude base-level markdown files
	'*.md'
].concat(getExcludes())

export default defineConfig({
	title: "Dovecot CE",
	description: "Dovecot CE Documentation",
	lang: "en-us",

	srcDir: ".",
	srcExclude: excludes,
	rewrites: {
		'docs/:path(.*)': ':path',
	},

	base: `/${base}/`,
	sitemap: {
		hostname: hostname,
	},

	vite: {
		build: {
			chunkSizeWarningLimit: 1000,
			rollupOptions: {
				output: {
					manualChunks(id) {
						if (id.startsWith(path.resolve(process.cwd(), 'lib/data'))) {
							return 'data-chunk-' + path.basename(id, '.data.js')
						}
						if (id.includes('node_modules')) {
							return 'vendor'
						}
					}
				}
			}
		},
		plugins: [
			pagefindPlugin(),
			dovecotVitepressInit(),
			dovecotIncludeWildcardPlugin(),
			dovecotVitepressLlmPlugin({
				hostname: hostname,
				ignore: excludes,
			})
		],
		resolve: {
			alias: {
				'@components': fileURLToPath(new URL('../components', import.meta.url))
			}
		},
	},

	ignoreDeadLinks: 'localhostLinks',
	metaChunk: true,

	themeConfig: {
		nav: [
			{
				text: '3.0 (Pro)',
				link: 'https://doc.dovecotpro.com/latest/'
			},
			{
				text: 'Dovecot Home',
				link: 'https://www.dovecot.org/'
			},
			{
				text: 'Packages',
				link: 'https://repo.dovecot.org/'
			},
		],

		sidebar: generateSidebar({
			documentRootPath: '/docs',
			useTitleFromFrontmatter: true,
			useFolderTitleFromIndexFile: true,
			includeFolderIndexFile: true,
			collapseDepth: 2,
			excludeFilesByFrontmatterFieldName: 'exclude',
			sortMenusByFrontmatterOrder: true,
			frontmatterOrderDefaultValue: 999,
		}),

		outline: "deep",
		externalLinkIcon: true,
		lastUpdated: {},

		docFooter: {
			prev: false,
			next: false,
		},
		footer: {
			copyright: 'Copyright © Open-Xchange GmbH',
		},

		logo: {
			light: '/dovecot_logo-light.svg',
			dark: '/dovecot_logo-dark.svg',
		},

		editLink: {
			pattern: 'https://github.com/dovecot/documentation/edit/main/:path'
		},

		socialLinks: [
			{ icon: 'github', link: 'https://github.com/dovecot/' },
		],

		/* Dovecot config. */
		dovecot: dovecotConfig,
	},

	markdown: {
		config: (md) => dovecotMdExtend(md),
		image: {
			lazyLoading: true,
		},
		languages: [
			JSON.parse(fs.readFileSync(path.resolve(lib_dirname, '../.vitepress/theme/doveconf.tmLanguage.json'), 'utf-8'))
		],
		math: true,
	},

	head: [
		['link', { rel: 'icon', type: 'image/x-icon', href: `/${base}/favicon.ico` } ]
	]

})

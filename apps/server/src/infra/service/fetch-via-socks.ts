import https from 'node:https'
import { gunzipSync } from 'node:zlib'
import { SocksProxyAgent } from 'socks-proxy-agent'

const agent = process.env.WX_PROXY_URL
  ? new SocksProxyAgent(process.env.WX_PROXY_URL!)
  : undefined

export function fetchViaSocks(url: string, options: {headers: Record<string, string>}): Promise<Response> {
  if (!agent) {
    return fetch(url, options)
  }

  return new Promise((resolve, reject) => {
    const req = https.get(url, {
      agent,
      headers: { ...options.headers, 'Accept-Encoding': 'gzip' },
      signal: AbortSignal.timeout(10_000),
    }, res => {
      const chunks: Buffer[] = []
      res.on('data', c => chunks.push(c))
      res.on('error', reject)
      res.on('end', () => {
        try {
          const raw = Buffer.concat(chunks)
          const body = res.headers['content-encoding'] === 'gzip' ? gunzipSync(raw) : raw
          resolve(new Response(body, {
            status: res.statusCode,
            headers: res.headers as Record<string, string>,
          }))
        } catch (e) {
          reject(e)
        }
      })
    })
    req.on('error', reject)
  })
}

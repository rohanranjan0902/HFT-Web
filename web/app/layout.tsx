export const metadata = {
  title: "HFT Order Book Demo",
  description: "Basic UI to submit orders and visualize an order book",
};

export default function RootLayout({ children }: { children: React.ReactNode }) {
  return (
    <html lang="en">
      <head />
      <body style={{ fontFamily: 'system-ui, -apple-system, Segoe UI, Roboto, Ubuntu, Cantarell, Noto Sans, Arial, sans-serif', background: '#0b1220', color: '#e6e8eb', margin: 0 }}>
        <div style={{ maxWidth: 1100, margin: '0 auto', padding: 24 }}>
          <header style={{ display: 'flex', alignItems: 'center', justifyContent: 'space-between', marginBottom: 16 }}>
            <h1 style={{ fontSize: 22, margin: 0 }}>HFT Order Book Demo</h1>
            <a href="https://vercel.com" target="_blank" rel="noreferrer" style={{ color: '#8b949e', fontSize: 14 }}>Deployed on Vercel</a>
          </header>
          {children}
          <footer style={{ marginTop: 24, fontSize: 12, color: '#9aa4af' }}>
            Client-side simulated engine for demo. Integrate real engine via WASM or external API later.
          </footer>
        </div>
      </body>
    </html>
  );
}

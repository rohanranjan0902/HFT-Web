import { create } from "zustand";

export type Side = "BUY" | "SELL";
export type OrderType = "MARKET" | "LIMIT";

type Order = {
  id: number;
  symbol: string;
  side: Side;
  type: OrderType;
  quantity: number;
  price?: number; // cents
};

type Book = {
  bids: Map<number, number>; // price -> qty
  asks: Map<number, number>;
  bestBid(): number;
  bestAsk(): number;
  addLimit(side: Side, price: number, qty: number): void;
  match(order: Order): void;
};

function makeBook(): Book {
  const bids = new Map<number, number>();
  const asks = new Map<number, number>();

  function bestBid() {
    let max = 0;
    for (const p of bids.keys()) max = Math.max(max, p);
    return max;
  }
  function bestAsk() {
    let min = 0;
    for (const p of asks.keys()) min = min === 0 ? p : Math.min(min, p);
    return min;
  }

  function addLimit(side: Side, price: number, qty: number) {
    const book = side === "BUY" ? bids : asks;
    book.set(price, (book.get(price) || 0) + qty);
  }

  function fillFrom(levels: Map<number, number>, needed: number, comparator: (a: number, b: number) => boolean) {
    // Consume from price levels following comparator order
    const prices = Array.from(levels.keys()).sort((a, b) => a - b);
    for (const price of prices) {
      if (!comparator(price, 0) || needed <= 0) break;
      const avail = levels.get(price) || 0;
      if (avail <= 0) { levels.delete(price); continue; }
      const used = Math.min(avail, needed);
      const left = avail - used;
      if (left > 0) levels.set(price, left); else levels.delete(price);
      needed -= used;
    }
    return needed;
  }

  function match(order: Order) {
    if (order.type === "MARKET") {
      if (order.side === "BUY") {
        // market buy -> consume asks from low to high
        let needed = order.quantity;
        const prices = Array.from(asks.keys()).sort((a,b)=>a-b);
        for (const price of prices) {
          if (needed <= 0) break;
          const avail = asks.get(price) || 0;
          const used = Math.min(avail, needed);
          const left = avail - used;
          if (left > 0) asks.set(price, left); else asks.delete(price);
          needed -= used;
        }
        if (needed > 0) {
          // unfilled quantity discarded (no resting market order)
        }
      } else {
        // market sell -> consume bids from high to low
        let needed = order.quantity;
        const prices = Array.from(bids.keys()).sort((a,b)=>b-a);
        for (const price of prices) {
          if (needed <= 0) break;
          const avail = bids.get(price) || 0;
          const used = Math.min(avail, needed);
          const left = avail - used;
          if (left > 0) bids.set(price, left); else bids.delete(price);
          needed -= used;
        }
      }
      return;
    }

    // LIMIT order
    if (order.side === "BUY") {
      // match against asks at or below limit
      let needed = order.quantity;
      const prices = Array.from(asks.keys()).sort((a,b)=>a-b);
      for (const price of prices) {
        if (needed <= 0) break;
        if (order.price! < price) break;
        const avail = asks.get(price) || 0;
        const used = Math.min(avail, needed);
        const left = avail - used;
        if (left > 0) asks.set(price, left); else asks.delete(price);
        needed -= used;
      }
      if (needed > 0) addLimit("BUY", order.price!, needed);
    } else {
      // SELL matches against bids at or above limit
      let needed = order.quantity;
      const prices = Array.from(bids.keys()).sort((a,b)=>b-a);
      for (const price of prices) {
        if (needed <= 0) break;
        if (order.price! > price) break;
        const avail = bids.get(price) || 0;
        const used = Math.min(avail, needed);
        const left = avail - used;
        if (left > 0) bids.set(price, left); else bids.delete(price);
        needed -= used;
      }
      if (needed > 0) addLimit("SELL", order.price!, needed);
    }
  }

  return { bids, asks, bestBid, bestAsk, addLimit, match };
}

let nextId = 1;

type EngineState = {
  book: Book;
  symbol: string;
  bids: [number, number][];
  asks: [number, number][];
  bestBid: number;
  bestAsk: number;
  submit(o: { side: Side; type: OrderType; price?: number; quantity: number; symbol: string; }): void;
};

export const useEngine = create<EngineState>((set, get) => {
  const book = makeBook();
  // seed some liquidity
  const mid = 12500;
  for (let i=0;i<10;i++) {
    book.addLimit("BUY", mid - i*5, 500 + i*100);
    book.addLimit("SELL", mid + i*5, 500 + i*100);
  }

  function snapshot() {
    const bidsArr = Array.from(book.bids.entries());
    const asksArr = Array.from(book.asks.entries());
    return {
      bids: bidsArr,
      asks: asksArr,
      bestBid: book.bestBid(),
      bestAsk: book.bestAsk(),
    };
  }

  return {
    book,
    symbol: "AAPL",
    ...snapshot(),
    submit(o) {
      const order: Order = { id: nextId++, ...o };
      book.match(order);
      set(snapshot());
    }
  };
});
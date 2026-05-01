import asyncio
import struct
import sqlite3
import argparse
import os

class TitanEngine:
    def __init__(self, db_path="titan.db"):
        self.db = sqlite3.connect(db_path, check_same_thread=False)
        self._init_db()

    def _init_db(self):
        self.db.executescript("""
        PRAGMA journal_mode=WAL;
        PRAGMA synchronous=NORMAL;
        PRAGMA temp_store=MEMORY;
        PRAGMA mmap_size=268435456; -- 256MB

        CREATE TABLE IF NOT EXISTS files(
            id INTEGER PRIMARY KEY,
            path TEXT UNIQUE,
            size INTEGER,
            mtime INTEGER
        );

        -- Better tokenizer for file paths
        CREATE VIRTUAL TABLE IF NOT EXISTS fts 
        USING fts5(
            path,
            content='files',
            content_rowid='id',
            tokenize='unicode61 remove_diacritics 2 tokenchars "/._-"'
        );

        -- INSERT trigger
        CREATE TRIGGER IF NOT EXISTS fts_ai AFTER INSERT ON files BEGIN
            INSERT INTO fts(rowid, path) VALUES (new.id, new.path);
        END;

        -- UPDATE trigger
        CREATE TRIGGER IF NOT EXISTS fts_au AFTER UPDATE ON files BEGIN
            UPDATE fts SET path = new.path WHERE rowid = new.id;
        END;

        -- DELETE trigger
        CREATE TRIGGER IF NOT EXISTS fts_ad AFTER DELETE ON files BEGIN
            DELETE FROM fts WHERE rowid = old.id;
        END;
        """)

    # -------- SCAN --------
    async def scan(self, root):
        if not os.path.exists("./scanner"):
            print("❌ scanner binary not found. Compile first (gcc -O3 scanner.c -o scanner -lpthread)")
            return

        proc = await asyncio.create_subprocess_exec(
            "./scanner", root,
            stdout=asyncio.subprocess.PIPE
        )

        buf = bytearray()
        batch = []
        total = 0

        print(f"⚡ Indexing: {root}\n")

        while True:
            chunk = await proc.stdout.read(131072)  # 128KB
            if not chunk:
                break

            buf.extend(chunk)
            pos = 0

            while len(buf) - pos >= 20:
                length, size, mtime = struct.unpack_from("Iqq", buf, pos)

                if len(buf) - pos < 20 + length + 1:
                    break

                path = buf[pos+20:pos+20+length].decode(
                    "utf-8", "surrogateescape"
                )

                batch.append((path, size, mtime))
                pos += 20 + length + 1

                if len(batch) >= 15000:
                    self._commit(batch)
                    total += len(batch)
                    print(f"📊 Indexed: {total}", end="\r")
                    batch.clear()

            del buf[:pos]

        if batch:
            self._commit(batch)
            total += len(batch)

        print(f"\n✅ Completed: {total} files indexed")

    # -------- DB COMMIT --------
    def _commit(self, batch):
        with self.db:  # Transaction
            self.db.executemany("""
            INSERT INTO files(path, size, mtime)
            VALUES (?, ?, ?)
            ON CONFLICT(path) DO UPDATE SET
                size=excluded.size,
                mtime=excluded.mtime
            """, batch)

    # -------- SEARCH --------
    def search(self, query, limit=20):
        # Prefix + ranking (BM25)
        q = query.strip() + "*"

        return self.db.execute("""
        SELECT f.path, f.size, bm25(fts) as rank
        FROM fts
        JOIN files f ON f.id = fts.rowid
        WHERE fts MATCH ?
        ORDER BY rank
        LIMIT ?
        """, (q, limit)).fetchall()


# -------- CLI --------
async def main():
    parser = argparse.ArgumentParser(
        description="⚡ Titan - Ultra Fast File Index & Search"
    )

    parser.add_argument("--index", help="Directory to index")
    parser.add_argument("--search", help="Search query")
    parser.add_argument("--limit", type=int, default=20)

    args = parser.parse_args()
    titan = TitanEngine()

    if args.index:
        await titan.scan(args.index)

    elif args.search:
        results = titan.search(args.search, args.limit)

        print(f"\n🔍 Results for: '{args.search}'\n")
        for path, size, rank in results:
            print(f"{path}  ({size} bytes)")

    else:
        parser.print_help()


if __name__ == "__main__":
    asyncio.run(main())

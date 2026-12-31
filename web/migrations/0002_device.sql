CREATE TABLE recorder (
  owner TEXT PRIMARY KEY REFERENCES user(id) ON DELETE CASCADE,
  digest TEXT NOT NULL UNIQUE,
  issued INTEGER NOT NULL,
  last_upload INTEGER
);
-- Keep the receipt after diary deletion so retries never restore a deleted clip.
CREATE TABLE receipt (
  owner TEXT NOT NULL REFERENCES user(id) ON DELETE CASCADE,
  clip TEXT NOT NULL,
  entry_id TEXT NOT NULL UNIQUE,
  PRIMARY KEY(owner,clip)
);

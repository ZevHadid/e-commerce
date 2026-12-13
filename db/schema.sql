CREATE DATABASE IF NOT EXISTS ecommerce_db;
USE ecommerce_db;

DROP TABLE IF EXISTS order_items;
DROP TABLE IF EXISTS orders;
DROP TABLE IF EXISTS inventory;
DROP TABLE IF EXISTS products;
DROP TABLE IF EXISTS categories;
DROP TABLE IF EXISTS warehouses;
DROP TABLE IF EXISTS admins;
DROP TABLE IF EXISTS users;

CREATE TABLE admins (
  id INT AUTO_INCREMENT PRIMARY KEY,
  username VARCHAR(50) NOT NULL UNIQUE,
  password_hash CHAR(64) NOT NULL
);

CREATE TABLE users (
  id INT AUTO_INCREMENT PRIMARY KEY,
  username VARCHAR(50) NOT NULL UNIQUE,
  password_hash CHAR(64) NOT NULL,
  full_name VARCHAR(100) NOT NULL
);

CREATE TABLE warehouses (
  id INT AUTO_INCREMENT PRIMARY KEY,
  name VARCHAR(100) NOT NULL,
  location VARCHAR(150) NOT NULL
);

-- ── NEW: first-class categories ──────────────────────────────────────────
CREATE TABLE categories (
  id INT AUTO_INCREMENT PRIMARY KEY,
  name VARCHAR(50) NOT NULL UNIQUE,
  description VARCHAR(255) NOT NULL DEFAULT '',
  created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE products (
  id INT AUTO_INCREMENT PRIMARY KEY,
  name VARCHAR(100) NOT NULL,
  category VARCHAR(50) NOT NULL,
  priority ENUM('low','medium','high','critical') NOT NULL DEFAULT 'medium',
  reorder_level INT NOT NULL DEFAULT 10,
  unit_price DECIMAL(10,2) NOT NULL DEFAULT 0.00,
  CONSTRAINT fk_products_category FOREIGN KEY (category)
    REFERENCES categories(name)
    ON UPDATE CASCADE ON DELETE RESTRICT
);

CREATE TABLE inventory (
  product_id INT NOT NULL,
  warehouse_id INT NOT NULL,
  quantity INT NOT NULL DEFAULT 0,
  PRIMARY KEY (product_id, warehouse_id),
  CONSTRAINT fk_inv_product   FOREIGN KEY (product_id)   REFERENCES products(id)   ON DELETE CASCADE,
  CONSTRAINT fk_inv_warehouse FOREIGN KEY (warehouse_id) REFERENCES warehouses(id) ON DELETE CASCADE
);

CREATE TABLE orders (
  id INT AUTO_INCREMENT PRIMARY KEY,
  customer_name VARCHAR(100) NOT NULL,
  user_id INT NULL,
  status ENUM('reserved','placed','shipped','cancelled') NOT NULL DEFAULT 'reserved',
  is_preorder TINYINT(1) NOT NULL DEFAULT 0,
  created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  CONSTRAINT fk_orders_user FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE SET NULL
);

CREATE TABLE order_items (
  order_id INT NOT NULL,
  product_id INT NOT NULL,
  warehouse_id INT NULL,
  quantity INT NOT NULL,
  PRIMARY KEY (order_id, product_id),
  CONSTRAINT fk_oi_order     FOREIGN KEY (order_id)     REFERENCES orders(id)     ON DELETE CASCADE,
  CONSTRAINT fk_oi_product   FOREIGN KEY (product_id)   REFERENCES products(id)   ON DELETE CASCADE,
  CONSTRAINT fk_oi_warehouse FOREIGN KEY (warehouse_id) REFERENCES warehouses(id) ON DELETE SET NULL
);

-- default admin: admin / admin123
INSERT INTO admins (username, password_hash) VALUES ('admin', SHA2('admin123', 256));

INSERT INTO warehouses (name, location) VALUES
  ('North Hub',   'Berlin'),
  ('South Hub',   'Munich'),
  ('Coastal Hub', 'Hamburg');

INSERT INTO categories (name, description) VALUES
  ('Peripherals', 'Mice, keyboards, and input devices'),
  ('Displays',    'Monitors and screens'),
  ('Accessories', 'Hubs, stands, and adapters'),
  ('Audio',       'Headsets and speakers');

INSERT INTO products (name, category, priority, reorder_level, unit_price) VALUES
  ('Wireless Mouse',      'Peripherals', 'high',     20,  24.99),
  ('Mechanical Keyboard', 'Peripherals', 'critical', 15,  89.00),
  ('27in Monitor',        'Displays',    'medium',   10, 219.00),
  ('USB-C Hub',           'Accessories', 'low',       8,  39.50),
  ('Laptop Stand',        'Accessories', 'medium',   12,  29.00),
  ('Noise Cancel Headset','Audio',       'high',     18, 149.00);

INSERT INTO inventory (product_id, warehouse_id, quantity) VALUES
  (1,1,40),(1,2,15),(1,3, 5),
  (2,1,12),(2,2, 3),(2,3, 0),
  (3,1, 6),(3,2, 9),(3,3, 2),
  (4,1,30),(4,2,25),(4,3,18),
  (5,1, 4),(5,2, 0),(5,3, 7),
  (6,1,22),(6,2,11),(6,3, 6);
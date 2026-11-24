/*****************************************************************************
 *
 *  Copyright (C) 2024  Bjarne von Horn, Ingenieurgemeinschaft IgH
 *
 *  This file is part of the IgH EtherCAT master userspace library.
 *
 *  The IgH EtherCAT master userspace library is free software; you can
 *  redistribute it and/or modify it under the terms of the GNU Lesser General
 *  Public License as published by the Free Software Foundation; version 2.1
 *  of the License.
 *
 *  The IgH EtherCAT master userspace library is distributed in the hope that
 *  it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 *  warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU Lesser General Public License for more details.
 *
 *  You should have received a copy of the GNU Lesser General Public License
 *  along with the IgH EtherCAT master userspace library. If not, see
 *  <http://www.gnu.org/licenses/>.
 *
 ****************************************************************************/

#pragma once

#include <ecrt.h>
#include <rtipc.h>

#include <iostream>
#include <iomanip>
#include <list>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct Offset
{
        int bytes;
        int bits;

        constexpr Offset(int bytes, int bits):
            bytes(bytes),
            bits(bits)
        {}

        constexpr bool operator!=(const Offset &other) const noexcept
        {
            return bytes != other.bytes || bits != other.bits;
        }

        constexpr bool operator==(const Offset &other) const noexcept
        {
            return !(*this != other);
        }
};

constexpr Offset NotFound(-1, -1);

struct pdo
{
        std::vector<ec_pdo_entry_info_t> entries;

        size_t sizeInBits() const;

        /* The returned offsets are relative to the start of the sync
         * manager, if the bit offset of the PDO is given. */
        Offset findEntry(
                uint16_t idx,
                uint8_t subindex,
                size_t pdo_bit_offset = 0) const;
        Offset
        findEntryByPos(unsigned int, size_t pdo_bit_offset = 0) const;
};

struct syncManager
{
        ec_direction_t dir;
        std::vector<std::pair<uint16_t /* index */, pdo>> pdos;

        pdo *findPdo(uint16_t index)
        {
            for (auto &assigned_pdo : pdos) {
                if (assigned_pdo.first == index) {
                    return &assigned_pdo.second;
                }
            }
            return nullptr;
        }

        pdo &addPdo(uint16_t index)
        {
            if (auto existing = findPdo(index)) {
                return *existing;
            }
            pdos.emplace_back(index, pdo());
            return pdos.back().second;
        }

        void clearPdos()
        {
            pdos.clear();
        }

        /* Like the real master, the PDOs of a sync manager are packed
         * bitwise one after another. Only the sync manager as a whole is
         * padded to full bytes. */
        size_t sizeInBytes() const;
        size_t pdoBitOffset(size_t pdo_pos) const;
};

class ec_address
{
    private:
        uint32_t value;

    public:
        ec_address(
                uint16_t alias, /**< Slave alias. */
                uint16_t position /**< Slave position. */):
            value(static_cast<uint32_t>(alias) << 16 | position)
        {}

        uint16_t getAlias() const { return value >> 16; }
        uint16_t getPosition() const { return value & 0xFFFF; }
        uint32_t getCombined() const { return value; }

        bool operator<(const ec_address &other) const noexcept
        {
            return value < other.value;
        }

        bool operator==(const ec_address &other) const noexcept
        {
            return value == other.value;
        }
};


class sdo_address
{
    private:
        uint32_t value;

    public:
        sdo_address(
                uint16_t index, /**< Slave alias. */
                uint8_t subindex /**< Slave position. */):
            value(static_cast<uint32_t>(index) << 8 | subindex)
        {}

        uint16_t getIndex() const { return value >> 8; }
        uint8_t getSubIndex() const { return value & 0xFF; }
        uint32_t getCombined() const { return value; }

        bool operator<(const sdo_address &other) const noexcept
        {
            return value < other.value;
        }

        bool operator==(const sdo_address &other) const noexcept
        {
            return value == other.value;
        }
};

struct ec_slave_config
{
        ec_address address;
        uint32_t vendor_id;    /**< Expected vendor ID. */
        uint32_t product_code; /**< Expected product code. */
        std::map<unsigned int, syncManager> sync_managers;
        std::map<sdo_address, std::basic_string<uint8_t>> sdos;

        ec_slave_config(
                ec_address address,
                uint32_t vendor_id, /**< Expected vendor ID. */
                uint32_t product_code /**< Expected product code. */):
            address(address),
            vendor_id(vendor_id),
            product_code(product_code)
        {}

        void dumpJson(std::ostream &out, int indent) const;
};

struct ec_domain
{
    private:
        /* The domain data is laid out like with the real master: Each
         * mapped sync manager is one contiguous block with its PDOs packed
         * bitwise. The RtIPC interface to the simulator, however, has one
         * variable per PDO, each starting at a byte boundary. The PDOs are
         * copied between both representations in process() and queue(). */
        struct PdoMap
        {
                size_t domain_bit_offset; /**< Bit offset in data. */
                size_t size_bits;
                size_t rt_offset; /**< Byte offset in rt_data. */
                ec_address slave_address;
                unsigned int syncManager;
                uint16_t pdo_index;
                ec_direction_t dir;

                PdoMap(size_t domain_bit_offset,
                       size_t size_bits,
                       size_t rt_offset,
                       ec_address slave_address,
                       unsigned int syncManager,
                       uint16_t pdo_index,
                       ec_direction_t dir):
                    domain_bit_offset(domain_bit_offset),
                    size_bits(size_bits),
                    rt_offset(rt_offset),
                    slave_address(slave_address),
                    syncManager(syncManager),
                    pdo_index(pdo_index),
                    dir(dir)
                {}

                size_t sizeInBytes() const { return (size_bits + 7) / 8; }
        };

        struct SyncManagerMap
        {
                size_t offset; /**< Byte offset in data. */
                ec_address slave_address;
                unsigned int syncManager;

                SyncManagerMap(
                        size_t offset,
                        ec_address slave_address,
                        unsigned int syncManager):
                    offset(offset),
                    slave_address(slave_address),
                    syncManager(syncManager)
                {}
        };

        std::vector<uint8_t> data;    /**< Process data (application). */
        std::vector<uint8_t> rt_data; /**< Per-PDO buffers for RtIPC. */
        std::vector<unsigned char> connected;
        std::vector<SyncManagerMap> mapped_sms;
        std::vector<PdoMap> mapped_pdos;
        rtipc_group *rt_group;
        const char *prefix;
        ec_master_t *master;
        bool activated_ = false;
        size_t numSlaves = 0;

    public:
        explicit ec_domain(
                struct rtipc *rtipc,
                const char *prefix,
                ec_master_t *master);

        uint8_t *getData() const
        {
            if (!activated_) {
                return nullptr;
            }
            return const_cast<uint8_t *>(data.data());
        }

        size_t getSize() const { return data.size(); }

        int activate();
        int process();
        int queue();

        size_t getNumSlaves() const { return numSlaves; }

        ssize_t map(ec_slave_config const &config, unsigned int syncManager);

        ec_master_t *getMaster() const { return master; }
};

struct ec_master
{
    private:
        struct RtIpcDeleter
        {
                void operator()(struct rtipc *r) const { rtipc_exit(r); }
        };

        std::string rt_ipc_dir;
        std::string rt_ipc_name;
        std::list<ec_domain> domains;
        std::map<ec_address, ec_slave_config> slaves;
        std::unique_ptr<struct rtipc, RtIpcDeleter> rt_ipc;
        int id_;

    public:
        explicit ec_master(int id);

        int activate();
        int deactivate();

        ec_domain *createDomain();

        int getNoSlaves() const { return slaves.size(); }
        int getId() const { return id_; }

        ec_slave_config_t *slave_config(
                uint16_t alias,       /**< Slave alias. */
                uint16_t position,    /**< Slave position. */
                uint32_t vendor_id,   /**< Expected vendor ID. */
                uint32_t product_code /**< Expected product code. */
        );
};

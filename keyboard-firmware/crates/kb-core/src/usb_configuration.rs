//! Allocation-free parsing of USB configuration descriptor blobs.
//!
//! This generic parser does not identify any Centerpiece Pro descriptor values.

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DescriptorError {
    InvalidDescriptor,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ConfigurationSummary {
    pub total_length: u16,
    pub configuration_value: u8,
    pub declared_interfaces: u8,
    pub observed_interfaces: u16,
    pub interface_descriptors: u16,
    pub endpoint_descriptors: u16,
    pub hid_class_descriptors: u16,
}

/// Parse a complete configuration descriptor blob and count its descriptors.
pub fn validate_configuration(bytes: &[u8]) -> Result<ConfigurationSummary, DescriptorError> {
    if bytes.len() < 9 || bytes[0] != 9 || bytes[1] != 0x02 {
        return Err(DescriptorError::InvalidDescriptor);
    }
    let total_length = u16::from_le_bytes([bytes[2], bytes[3]]);
    if usize::from(total_length) != bytes.len() {
        return Err(DescriptorError::InvalidDescriptor);
    }

    let mut seen_interfaces = [false; 256];
    let mut observed_interfaces = 0u16;
    let mut interface_descriptors = 0u16;
    let mut endpoint_descriptors = 0u16;
    let mut hid_class_descriptors = 0u16;
    let mut current_expected_endpoints: Option<u8> = None;
    let mut current_observed_endpoints = 0u16;
    let mut offset = 9usize;

    while offset < bytes.len() {
        let length = usize::from(
            *bytes
                .get(offset)
                .ok_or(DescriptorError::InvalidDescriptor)?,
        );
        let descriptor_type = *bytes
            .get(offset + 1)
            .ok_or(DescriptorError::InvalidDescriptor)?;
        if length < 2
            || offset
                .checked_add(length)
                .filter(|end| *end <= bytes.len())
                .is_none()
        {
            return Err(DescriptorError::InvalidDescriptor);
        }
        match descriptor_type {
            0x04 => {
                if length != 9 {
                    return Err(DescriptorError::InvalidDescriptor);
                }
                if let Some(expected) = current_expected_endpoints {
                    if current_observed_endpoints != u16::from(expected) {
                        return Err(DescriptorError::InvalidDescriptor);
                    }
                }
                let number = usize::from(bytes[offset + 2]);
                if !seen_interfaces[number] {
                    seen_interfaces[number] = true;
                    observed_interfaces += 1;
                }
                interface_descriptors += 1;
                current_expected_endpoints = Some(bytes[offset + 4]);
                current_observed_endpoints = 0;
            }
            0x05 => {
                if length < 7 || current_expected_endpoints.is_none() {
                    return Err(DescriptorError::InvalidDescriptor);
                }
                current_observed_endpoints += 1;
                endpoint_descriptors += 1;
            }
            0x21 => {
                if length < 6 {
                    return Err(DescriptorError::InvalidDescriptor);
                }
                hid_class_descriptors += 1;
            }
            _ => {}
        }
        offset += length;
    }

    if let Some(expected) = current_expected_endpoints {
        if current_observed_endpoints != u16::from(expected) {
            return Err(DescriptorError::InvalidDescriptor);
        }
    }

    if observed_interfaces != u16::from(bytes[4]) {
        return Err(DescriptorError::InvalidDescriptor);
    }

    Ok(ConfigurationSummary {
        total_length,
        configuration_value: bytes[5],
        declared_interfaces: bytes[4],
        observed_interfaces,
        interface_descriptors,
        endpoint_descriptors,
        hid_class_descriptors,
    })
}
